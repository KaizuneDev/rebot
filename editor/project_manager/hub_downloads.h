/**************************************************************************/
/*  hub_downloads.h                                                       */
/**************************************************************************/
/*                         This file is part of:                          */
/*                             GODOT ENGINE                               */
/*                        https://godotengine.org                         */
/**************************************************************************/
/* Copyright (c) 2014-present Godot Engine contributors (see AUTHORS.md). */
/* Copyright (c) 2007-2014 Juan Linietsky, Ariel Manzur.                  */
/*                                                                        */
/* Permission is hereby granted, free of charge, to any person obtaining  */
/* a copy of this software and associated documentation files (the        */
/* "Software"), to deal in the Software without restriction, including    */
/* without limitation the rights to use, copy, modify, merge, publish,    */
/* distribute, sublicense, and/or sell copies of the Software, and to     */
/* permit persons to whom the Software is furnished to do so, subject to  */
/* the following conditions:                                              */
/*                                                                        */
/* The above copyright notice and this permission notice shall be         */
/* included in all copies or substantial portions of the Software.        */
/*                                                                        */
/* THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND,        */
/* EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF     */
/* MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. */
/* IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY   */
/* CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT,   */
/* TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE      */
/* SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.                 */
/**************************************************************************/

#pragma once

// SPDX-License-Identifier: MIT
// Copyright (c) Rebot contributors

#include "core/io/dir_access.h"
#include "core/io/file_access.h"
#include "core/object/callable_mp.h"
#include "core/os/os.h"
#include "core/os/thread.h"
#include "editor/file_system/editor_paths.h"
#include "editor/settings/editor_settings.h"
#include "scene/gui/box_container.h"
#include "scene/gui/button.h"
#include "scene/gui/label.h"
#include "scene/gui/line_edit.h"
#include "scene/gui/link_button.h"
#include "scene/gui/progress_bar.h"
#include "scene/main/http_request.h"

// Serialized transfers. Only user-supplied SHA-256 identifiers become filenames.
// Never execute downloaded code, auto-install an archive or persist signed URLs.
class HubDownloads : public VBoxContainer {
	GDCLASS(HubDownloads, VBoxContainer);

	struct Task {
		String url;
		String sha;
	};
	List<Task> queue;
	String folder;
	String temporary;
	LineEdit *url = nullptr;
	LineEdit *sha = nullptr;
	Label *status = nullptr;
	Label *pending = nullptr;
	Label *history = nullptr;
	ProgressBar *progress = nullptr;
	HTTPRequest *request_node = nullptr;
	Button *hold = nullptr;
	Button *cancel = nullptr;
	Button *retry = nullptr;
	Thread verifier;
	SafeFlag verified;
	String computed_hash;
	uint64_t started = 0;
	bool checking = false;
	bool failed = false;

	static void _verify(void *p_self) {
		HubDownloads *self = static_cast<HubDownloads *>(p_self);
		self->computed_hash = FileAccess::get_sha256(self->temporary);
		self->verified.set();
	}

	String _destination() const {
		return folder.path_join(queue.front()->get().sha + ".zip");
	}

	void _refresh() {
		String text;
		for (const Task &item : queue) {
			text += item.sha.left(16) + "...   " + item.url.get_slice("/", 2).left(48) + "\n";
		}
		pending->set_text(text);
		cancel->set_disabled(queue.is_empty() || checking);
		retry->set_visible(failed);
		hold->set_text(hold->is_pressed() ? TTR("Resume queue") : TTR("Pause queue"));
		set_process(request_node || checking);
	}

	void _refresh_history() {
		String text = folder + "\n";
		Ref<DirAccess> dir = DirAccess::open(folder);
		if (dir.is_valid()) {
			for (const String &file : dir->get_files()) {
				if (file.ends_with(".zip") && file.length() == 68 && file.get_basename().is_valid_hex_number(false)) {
					text += "\n" + file;
				}
			}
		}
		history->set_text(text);
	}

	void _release_request() {
		if (request_node) {
			request_node->cancel_request();
			request_node->queue_free();
			request_node = nullptr;
		}
	}

	void _discard_partial() {
		if (!temporary.is_empty()) {
			if (FileAccess::exists(temporary)) {
				DirAccess::remove_absolute(temporary);
			}
			DirAccess::remove_absolute(temporary.get_base_dir());
			temporary = String();
		}
	}

	void _fail(const String &p_message) {
		_release_request();
		_discard_partial();
		failed = true;
		status->set_text(p_message);
		_refresh();
	}

	void _received(int p_result, int p_status, const PackedStringArray &p_headers, const PackedByteArray &p_data, ObjectID p_source) {
		if (!request_node || request_node->get_instance_id() != p_source) {
			return;
		}
		if (p_result != HTTPRequest::RESULT_SUCCESS || p_status != 200) {
			_fail(vformat(TTR("Transfer failed (HTTP %d, result %d). Retry or cancel."), p_status, p_result));
			return;
		}
		_release_request();
		status->set_text(TTR("Checking SHA-256..."));
		checking = true;
		verified.clear();
		verifier.start(_verify, this);
		_refresh();
	}

	void _next() {
		_refresh();
		if (queue.is_empty() || request_node || checking || hold->is_pressed() || failed) {
			return;
		}
		if (int(EDITOR_GET("network/connection/network_mode")) != EditorSettings::NETWORK_ONLINE) {
			_fail(TTR("Offline. Enable network access in Preferences, then retry."));
			return;
		}
		const String staging = folder.path_join(vformat(".transfer-%d-%d", OS::get_singleton()->get_process_id(), OS::get_singleton()->get_ticks_usec()));
		if (DirAccess::make_dir_recursive_absolute(folder) != OK || DirAccess::make_dir_absolute(staging) != OK) {
			_fail(TTR("Cannot create download directory."));
			return;
		}
		temporary = staging.path_join("package.part");
		if (FileAccess::exists(_destination())) {
			_fail(TTR("Destination already exists. Nothing overwritten."));
			return;
		}
		request_node = memnew(HTTPRequest);
		add_child(request_node);
		request_node->set_use_threads(true);
		request_node->set_max_redirects(0);
		request_node->set_body_size_limit(1024 * 1024 * 1024);
		request_node->set_download_file(temporary);
		request_node->set_accept_gzip(false);
		request_node->set_timeout(1800);
		request_node->connect("request_completed", callable_mp(this, &HubDownloads::_received).bind(request_node->get_instance_id()));
		started = OS::get_singleton()->get_ticks_msec();
		progress->set_value(0);
		if (request_node->request(queue.front()->get().url) != OK) {
			_fail(TTR("Cannot start HTTPS transfer."));
			return;
		}
		_refresh();
	}

	void _enqueue() {
		const String address = url->get_text().strip_edges();
		const String digest = sha->get_text().strip_edges().to_lower();
		const String host = address.get_slice("/", 2);
		if (!address.begins_with("https://") || host.is_empty() || address.contains("@") || address.contains("\\") || digest.length() != 64 || !digest.is_valid_hex_number(false)) {
			status->set_text(TTR("Enter a direct HTTPS URL and a 64-digit SHA-256 digest."));
			return;
		}
		queue.push_back(Task{ address, digest });
		url->clear();
		sha->clear();
		_next();
	}

	void _retry() {
		failed = false;
		_next();
	}

	void _cancel() {
		if (!queue.is_empty() && !checking) {
			_release_request();
			_discard_partial();
			queue.pop_front();
			progress->set_value(0);
			status->set_text(TTR("Canceled"));
			_retry();
		}
	}

	void _reveal() {
		if (DirAccess::make_dir_recursive_absolute(folder) == OK) {
			OS::get_singleton()->shell_show_in_file_manager(folder, true);
		} else {
			status->set_text(TTR("Cannot create download directory."));
		}
	}

protected:
	void _notification(int p_what) {
		if (p_what == NOTIFICATION_EXIT_TREE) {
			if (checking) {
				verifier.wait_to_finish();
				checking = false;
			}
			_release_request();
			_discard_partial();
		} else if (p_what == NOTIFICATION_PROCESS && checking && verified.is_set()) {
			verifier.wait_to_finish();
			checking = false;
			if (computed_hash != queue.front()->get().sha) {
				_fail(TTR("Checksum mismatch. Partial file discarded."));
				return;
			}
			if (FileAccess::exists(_destination()) || DirAccess::rename_absolute(temporary, _destination()) != OK) {
				_fail(TTR("Cannot save verified package."));
				return;
			}
			_discard_partial();
			status->set_text(TTR("Verified and saved. No files installed."));
			progress->set_value(100);
			queue.pop_front();
			_refresh_history();
			_next();
		} else if (p_what == NOTIFICATION_PROCESS && request_node) {
			const int bytes = request_node->get_downloaded_bytes();
			const int total = request_node->get_body_size();
			const double elapsed = (OS::get_singleton()->get_ticks_msec() - started) / 1000.0;
			const double speed = bytes / MAX(0.1, elapsed);
			String text = vformat("%.2f MiB    %.2f MiB/s", bytes / 1048576.0, speed / 1048576.0);
			if (total > 0 && speed > 0) {
				progress->set_value(100.0 * bytes / total);
				text += vformat("    ETA %.0f s", MAX(0, total - bytes) / speed);
			}
			status->set_text(text);
		}
	}

public:
	HubDownloads() {
		folder = EditorPaths::get_singleton()->get_data_dir().path_join("Rebot/Downloads");
		url = memnew(LineEdit);
		url->set_placeholder(TTRC("Direct HTTPS package URL"));
		add_child(url);
		sha = memnew(LineEdit);
		sha->set_placeholder(TTRC("SHA-256 from a trusted source"));
		add_child(sha);
		HBoxContainer *toolbar = memnew(HBoxContainer);
		add_child(toolbar);
		auto action = [&](const String &p_title, const Callable &p_method) {
			Button *button = memnew(Button);
			button->set_text(p_title);
			button->connect("pressed", p_method);
			toolbar->add_child(button);
			return button;
		};
		action(TTRC("Queue"), callable_mp(this, &HubDownloads::_enqueue));
		hold = action("", callable_mp(this, &HubDownloads::_next));
		hold->set_toggle_mode(true);
		cancel = action(TTRC("Cancel"), callable_mp(this, &HubDownloads::_cancel));
		retry = action(TTRC("Retry"), callable_mp(this, &HubDownloads::_retry));
		action(TTRC("Folder"), callable_mp(this, &HubDownloads::_reveal));
		progress = memnew(ProgressBar);
		add_child(progress);
		status = memnew(Label);
		status->set_autowrap_mode(TextServer::AUTOWRAP_WORD_SMART);
		add_child(status);
		pending = memnew(Label);
		pending->set_clip_text(true);
		add_child(pending);
		add_child(memnew(Label(TTRC("Local packages"))));
		history = memnew(Label);
		history->set_autowrap_mode(TextServer::AUTOWRAP_WORD_SMART);
		history->set_theme_type_variation("HubBody");
		add_child(history);
		_refresh_history();
		_refresh();
	}
};
