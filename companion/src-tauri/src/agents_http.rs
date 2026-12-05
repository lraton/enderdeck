use crate::state::{AgentRecord, SharedState};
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
                    let rec = AgentRecord {
                        id: p.id.clone(),
                        name: p.name.unwrap_or_else(|| p.id.clone()),
                        kind: p.kind.unwrap_or_else(|| "generic".into()),
                        model: p.model.unwrap_or_else(|| "default".into()),
                        state: p.st.unwrap_or_else(|| "run".into()),
                        msg: p.msg.unwrap_or_default(),
                        decision: None,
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
                    let mut guard = state.lock().unwrap();
                    guard.agents.insert(rec.id.clone(), rec);
                    guard.tx_queue.push(pkt);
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
                    state.lock().unwrap().tx_queue.push(pkt);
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
