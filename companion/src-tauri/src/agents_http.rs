use crate::state::{AgentLogEntry, AgentRecord, SharedState};
use chrono::Local;
use serde::Deserialize;
use serde_json::json;
use std::thread;
use tiny_http::{Header, Method, Response, Server};

#[derive(Deserialize)]
struct AgentPayload {
    id: String,
    name: Option<String>,
    kind: Option<String>,
    model: Option<String>,
    st: Option<String>,
    msg: Option<String>,
}

#[derive(Deserialize)]
struct NotifyPayload {
    app: Option<String>,
    title: Option<String>,
    body: Option<String>,
}

pub fn start_agents_http_server(state: SharedState) {
    thread::spawn(move || {
        let Ok(server) = Server::http("127.0.0.1:17350") else {
            return;
        };

        for mut req in server.incoming_requests() {
            let url = req.url().to_string();
            let method = req.method().clone();

            if method == Method::Post && url == "/agent" {
                let mut body = String::new();
                let _ = req.as_reader().read_to_string(&mut body);
                if let Ok(p) = serde_json::from_str::<AgentPayload>(&body) {
                    let ts = Local::now().format("%H:%M:%S").to_string();
                    let st_str = p.st.unwrap_or_else(|| "run".into());
                    let msg_str = p.msg.unwrap_or_default();
                    let name_str = p.name.unwrap_or_else(|| p.id.clone());
                    let kind_str = p.kind.unwrap_or_else(|| "generic".into());
                    let model_str = p.model.unwrap_or_else(|| "default".into());

                    let mut guard = state.lock().unwrap();
                    let mut logs = guard
                        .agents
                        .get(&p.id)
                        .map(|existing| existing.logs.clone())
                        .unwrap_or_default();
                    let log_line = if msg_str.is_empty() {
                        format!("[{}] {}", st_str.to_uppercase(), name_str)
                    } else {
                        msg_str.clone()
                    };
                    logs.push(AgentLogEntry {
                        ts: ts.clone(),
                        state: st_str.clone(),
                        line: log_line.clone(),
                    });
                    if logs.len() > 40 {
                        let excess = logs.len() - 40;
                        logs.drain(0..excess);
                    }

                    let rec = AgentRecord {
                        id: p.id.clone(),
                        name: name_str,
                        kind: kind_str,
                        model: model_str,
                        state: st_str,
                        msg: msg_str,
                        decision: None,
                        logs,
                    };
                    let pkt = json!({
                        "t": "agent",
                        "id": rec.id,
                        "name": rec.name,
                        "kind": rec.kind,
                        "model": rec.model,
                        "st": rec.state,
                        "msg": rec.msg
                    })
                    .to_string();
                    let log_pkt = json!({
                        "t": "agent_log",
                        "id": rec.id,
                        "ts": ts,
                        "st": rec.state,
                        "line": log_line
                    })
                    .to_string();
                    guard.agents.insert(rec.id.clone(), rec);
                    guard.push_tx(pkt);
                    guard.push_usb_tx(log_pkt);
                    let _ = req.respond(json_resp(200, "{\"ok\":true}"));
                } else {
                    let _ = req.respond(json_resp(400, "{\"error\":\"invalid json\"}"));
                }
            } else if method == Method::Get && url.starts_with("/agent/") {
                let id = url.trim_start_matches("/agent/").trim_end_matches("/status");
                let guard = state.lock().unwrap();
                let body = if let Some(ag) = guard.agents.get(id) {
                    serde_json::to_string(ag).unwrap_or_else(|_| "{}".into())
                } else {
                    "{\"error\":\"not_found\"}".into()
                };
                let _ = req.respond(json_resp(200, &body));
            } else if method == Method::Post && url == "/notify" {
                let mut body = String::new();
                let _ = req.as_reader().read_to_string(&mut body);
                if let Ok(p) = serde_json::from_str::<NotifyPayload>(&body) {
                    let pkt = json!({
                        "t": "notify",
                        "app": p.app.unwrap_or_else(|| "PC".into()),
                        "title": p.title.unwrap_or_default(),
                        "body": p.body.unwrap_or_default()
                    })
                    .to_string();
                    state.lock().unwrap().push_tx(pkt);
                    let _ = req.respond(json_resp(200, "{\"ok\":true}"));
                } else {
                    let _ = req.respond(json_resp(400, "{\"error\":\"invalid json\"}"));
                }
            } else {
                let _ = req.respond(json_resp(404, "{\"error\":\"not_found\"}"));
            }
        }
    });
}

fn json_resp(code: u16, body: &str) -> Response<std::io::Cursor<Vec<u8>>> {
    let hdr = Header::from_bytes(&b"Content-Type"[..], &b"application/json"[..]).unwrap();
    Response::from_string(body).with_status_code(code).with_header(hdr)
}
