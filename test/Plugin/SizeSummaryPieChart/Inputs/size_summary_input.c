// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear

__attribute__((used)) int writable_data = 7;
__attribute__((used, section(".bss.test"))) int zero_data;
__attribute__((used)) const int readonly_data = 3;

int foo(void) { return writable_data + zero_data + readonly_data; }
int main(void) { return foo(); }
