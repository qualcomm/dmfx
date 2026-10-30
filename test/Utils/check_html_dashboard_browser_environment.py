# Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
# SPDX-License-Identifier: BSD-3-Clause-Clear

import os
from unittest.mock import patch

from check_html_dashboard_browser import browser_environment


with patch.dict(os.environ, {
    "LD_PRELOAD": "/test/libclang_rt.asan.so",
    "ASAN_OPTIONS": "abort_on_error=1",
    "UBSAN_OPTIONS": "halt_on_error=1",
    "DMFX_BROWSER_ENV_TEST": "preserved",
}):
    environment = browser_environment()
    assert "LD_PRELOAD" not in environment
    assert environment["ASAN_OPTIONS"] == "abort_on_error=1"
    assert environment["UBSAN_OPTIONS"] == "halt_on_error=1"
    assert environment["DMFX_BROWSER_ENV_TEST"] == "preserved"
    assert os.environ["LD_PRELOAD"] == "/test/libclang_rt.asan.so"

with patch.dict(os.environ, clear=True):
    assert browser_environment() == {}

print("Browser sanitizer environment isolation passed")
