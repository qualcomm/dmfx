// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear

int foo() { return 1; }
int bar() { return 3; }
int baz() { return foo() + bar(); }
