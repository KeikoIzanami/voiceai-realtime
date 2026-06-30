#[cfg_attr(not(windows), allow(dead_code))]
mod event;
mod tts;

use anyhow::Result;
use clap::Parser;

use crate::tts::TtsWorker;

#[cfg(windows)]
use std::sync::Arc;

#[cfg(windows)]
use anyhow::Context;

#[cfg(windows)]
use tokio::sync::mpsc;

#[cfg(windows)]
use crate::event::SubtitleEvent;

pub const DEFAULT_PIPE: &str = r"\\.\pipe\universal_text_hook";

#[derive(Parser, Debug)]
#[command(name = "subtitle-bridge")]
#[command(about = "Pipe subtitle từ game hook → Supertonic 3 TTS")]
struct Args {
    /// Tên voice Supertonic 3 (M1, F1, ...)
    #[arg(long, default_value = "M1")]
    voice: String,

    /// Mã ngôn ngữ ISO (vi, en, ko, ja, ...). Supertonic 3 hỗ trợ 31 ngôn ngữ.
    #[arg(long, default_value = "vi")]
    lang: String,

    /// Chỉ in subtitle, không TTS
    #[arg(long)]
    no_tts: bool,

    /// Windows named pipe (phải khớp với DLL)
    #[arg(long, default_value = DEFAULT_PIPE)]
    pipe: String,

    /// Thử TTS một câu rồi thoát (không cần game)
    #[arg(long)]
    test_tts: Option<String>,
}

#[tokio::main]
async fn main() -> Result<()> {
    let args = Args::parse();

    if let Some(text) = args.test_tts {
        let worker = TtsWorker::new(&args.voice, &args.lang).await?;
        println!("Test TTS ({}, {}): {}", args.voice, args.lang, text);
        worker.speak(&text).await?;
        return Ok(());
    }

    #[cfg(not(windows))]
    {
        anyhow::bail!(
            "subtitle-bridge cần Windows (named pipe từ UniversalTextHook.dll).\n\
             Thử TTS: cargo run -- --test-tts \"Xin chào\""
        );
    }

    #[cfg(windows)]
    {
        run_pipe_server(args).await
    }
}

#[cfg(windows)]
async fn run_pipe_server(args: Args) -> Result<()> {
    use tokio::io::AsyncBufReadExt;
    use tokio::io::BufReader;
    use tokio::net::windows::named_pipe::ServerOptions;

    let (tx, mut rx) = mpsc::channel::<SubtitleEvent>(64);
    let tts: Option<Arc<TtsWorker>> = if args.no_tts {
        None
    } else {
        println!(
            "Đang tải Supertonic 3 (lần đầu có thể mất vài phút)..."
        );
        Some(Arc::new(
            TtsWorker::new(&args.voice, &args.lang)
                .await
                .context("Khởi tạo Supertonic 3 thất bại")?,
        ))
    };

    if let Some(ref worker) = tts {
        let w = Arc::clone(worker);
        tokio::spawn(async move {
            while let Some(evt) = rx.recv().await {
                if let Err(err) = w.speak(&evt.text).await {
                    eprintln!("[TTS lỗi] {err:#}");
                }
            }
        });
    } else {
        tokio::spawn(async move {
            while rx.recv().await.is_some() {}
        });
    }

    println!("Pipe server: {}", args.pipe);
    println!("Chạy game + inject DLL. Ctrl+C để dừng.\n");

    let mut first_instance = true;
    loop {
        let mut opts = ServerOptions::new();
        if first_instance {
            opts = opts.first_pipe_instance(true);
            first_instance = false;
        }

        let server = opts
            .create(&args.pipe)
            .with_context(|| format!("CreateNamedPipe failed: {}", args.pipe))?;

        server
            .connect()
            .await
            .context("Chờ DLL kết nối pipe...")?;

        let reader = BufReader::new(server);
        let mut lines = reader.lines();

        while let Some(line) = lines.next_line().await? {
            if let Some(evt) = SubtitleEvent::from_json_line(&line) {
                event::print_event(&evt);
                if tts.is_some() && evt.should_speak() {
                    let _ = tx.send(evt).await;
                }
            }
        }
    }
}
