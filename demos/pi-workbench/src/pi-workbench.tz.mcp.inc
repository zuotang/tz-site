// Private state for one stdio session. No UI worker, keys or model connection.
fn mcp_initial() -> workbench_state.State {
    let empty = workbench_state.empty_messages()
    let reply_slots = list<i64>()
    let sessions = workbench_state.initial_sessions(empty: empty)
    return workbench_state.State { markdown_blocks: chat_markdown.empty(), markdown_tail_kind: 0, markdown_tail_body: "", sessions: sessions, current: 0, session_name: "新会话 1",
            messages: empty, draft: "", retry_draft: "", pending_reply: false, reply_slots: reply_slots, file_name: "", file_label: "", file_content: "", picking: 0,
            status: "READY", busy: 0, serial: 0, response: "", reasoning: "", reasoning_active: false, thought_mode: 0, local_model: false, deepseek: false, deepseek_level: 2, auto_tools: false, thinking: 0, thinking_menu: false, request_history: "", context_summary: "", context_cut: 0, force_compact: false, reply_ok: false, action: "发送", scroll_y: 0,
            edit_key: "", reveal_key: false, settings_job: 0, edit_local: true, edit_model: "", edit_port: "", edit_host: "", edit_system: "", settings_note: "", active_model: "", mcp_available: false, mcp_on: false, mcp_pending: false, mcp_note: "", history_compacted: false,
            active_tool: "", tool_trace: empty, open_tool: -1,
            left_visible: true, right_visible: true, inspector_tab: 0, compact: false, wide_left: true, wide_right: true,
            browser_enabled: false, browser_mode: false, browser_task: "", browser_url: "", browser_tab: "", browser_agent: "chatgpt.com", browser_note: "", browser_result: "", browser_message: "", response_label: "TZ",
            coach_task: "", coach_source: "", coach_expected: "", coach_use_mcp: true, coach_job: 0, coach_note: "", coach_output: "" }
}

fn mcp_result(before: workbench_state.State, after: workbench_state.State, tool: string) -> Result<string, string> {
    if tool == "session.create" || tool == "session.branch" {
        if after.current == before.current { return err(after.status) }
        return ok(after.session_name)
    }
    if tool == "chat.set_draft" {
        let size = text.len(after.draft)
        let name = after.session_name
        return ok("${name} 草稿已更新，${size} 字节")
    }
    if tool == "context.compact_next" && after.force_compact { return ok(after.status) }
    return err("未执行操作")
}
