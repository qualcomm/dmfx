// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear

__attribute__((section(".text.keep"), used)) int keep_function(void) {
  return 1;
}

__attribute__((section(".text.wild"), used)) int wildcard_function(void) {
  return 2;
}

__attribute__((section(".data.custom"), used)) int custom_data = 3;

int main(void) { return keep_function() + wildcard_function() + custom_data; }
