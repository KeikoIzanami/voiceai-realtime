use std::io::Cursor;

use anyhow::{Context, Result};
use rodio::{Decoder, OutputStream, Sink};
use st_tts::Tts;

pub struct TtsWorker {
    tts: Tts,
    lang: String,
}

impl TtsWorker {
    pub async fn new(voice: &str, lang: &str) -> Result<Self> {
        let tts = Tts::new("Supertone/supertonic-3", voice)
            .await
            .with_context(|| format!("Tải model Supertonic 3, voice={voice}"))?;
        Ok(Self {
            tts,
            lang: lang.to_string(),
        })
    }

    pub async fn speak(&self, text: &str) -> Result<()> {
        let wav = self
            .tts
            .synthesize_wav(text, &self.lang, None)
            .await
            .context("Supertonic synthesize_wav")?;

        play_wav(&wav).context("Phát audio")?;
        Ok(())
    }
}

fn play_wav(wav: &[u8]) -> Result<()> {
    let (_stream, handle) = OutputStream::try_default().context("Mở audio output")?;
    let sink = Sink::try_new(&handle).context("Tạo audio sink")?;
    let cursor = Cursor::new(wav.to_vec());
    let source = Decoder::new(cursor).context("Decode WAV")?;
    sink.append(source);
    sink.sleep_until_end();
    Ok(())
}
