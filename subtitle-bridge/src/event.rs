use serde::Deserialize;

#[derive(Debug, Clone)]
pub struct SubtitleEvent {
    pub source: String,
    pub text: String,
    pub timestamp: String,
}

#[derive(Deserialize)]
struct RawEvent {
    source: String,
    text: String,
    timestamp: Option<String>,
}

impl SubtitleEvent {
    pub fn from_json_line(line: &str) -> Option<Self> {
        let raw: RawEvent = serde_json::from_str(line).ok()?;
        Some(Self {
            source: raw.source,
            text: raw.text,
            timestamp: raw.timestamp.unwrap_or_default(),
        })
    }

    pub fn should_speak(&self) -> bool {
        !matches!(
            self.source.as_str(),
            "engine" | "advice" | "status" | "warn" | "error"
        ) && !self.text.trim().is_empty()
    }
}

pub fn print_event(evt: &SubtitleEvent) {
    if matches!(
        evt.source.as_str(),
        "engine" | "advice" | "status" | "warn" | "error"
    ) {
        println!("[{}] {}", evt.source, evt.text);
    } else {
        println!(
            "[{}] ({}) {}",
            evt.timestamp, evt.source, evt.text
        );
    }
}
