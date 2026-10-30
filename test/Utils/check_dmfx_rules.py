#!/usr/bin/env python3

# Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
# SPDX-License-Identifier: BSD-3-Clause-Clear

import sys
from pathlib import Path


def fail(message):
    raise AssertionError(message)


def main():
    if len(sys.argv) != 2:
        fail("usage: check_dmfx_rules.py MAPFILE")

    import DMFXPy

    map_file = DMFXPy.load_full_map_file(sys.argv[1])
    strings = map_file.strings
    rules = DMFXPy.load_rules(sys.argv[1])
    map_file_rules = map_file.rules
    output_sections = map_file.outputSections
    input_sections = map_file.inputSections

    if len(rules) != len(map_file_rules):
        fail("rule loader disagrees with load_full_map_file")
    for index, (rule, map_file_rule) in enumerate(zip(rules, map_file_rules)):
        for field in (
            "rule_id",
            "output_section_id",
            "rule_string_id",
            "rule_kind",
            "rule_matched_count",
            "matched_time",
            "is_internal",
            "is_linker_inserted",
            "is_keep",
            "has_expressions",
            "does_expression_modify_dot",
        ):
            if getattr(rule, field) != getattr(map_file_rule, field):
                fail(f"loader rule {index} field {field} disagrees with MapFile")

    if len(rules) <= 1:
        fail("expected sentinel plus linker script rules")

    rule_by_id = {rule.rule_id: rule for rule in rules}
    if set(rule_by_id) != set(range(len(rules))):
        fail(f"rule IDs are not contiguous: {sorted(rule_by_id)}")

    output_rule_ids = set()
    for output_id, output_section in enumerate(output_sections):
        for rule_id in output_section.rule_id:
            rule = rule_by_id.get(rule_id)
            if rule is None:
                fail(f"output section {output_id} references missing rule {rule_id}")
            if rule.output_section_id != output_id:
                fail(
                    f"rule {rule_id} points to output section "
                    f"{rule.output_section_id}, expected {output_id}"
                )
            output_rule_ids.add(rule_id)

    for input_id, input_section in enumerate(input_sections):
        rule_id = input_section.linker_script_rule_id
        if not rule_id:
            continue
        rule = rule_by_id.get(rule_id)
        if rule is None:
            fail(f"input section {input_id} references missing rule {rule_id}")
        if rule.output_section_id != input_section.output_section_id:
            fail(
                f"input section {input_id} maps to output section "
                f"{input_section.output_section_id}, but rule {rule_id} maps to "
                f"{rule.output_section_id}"
            )
        if rule.output_section_id and rule_id not in output_rule_ids:
            fail(f"input section {input_id} references unlisted rule {rule_id}")

    rule_text = {
        rule.rule_id: strings[rule.rule_string_id]
        for rule in rules[1:]
        if rule.rule_string_id < len(strings)
    }
    keep_rules = [rule for rule_id, rule in rule_by_id.items() if "text.keep" in rule_text.get(rule_id, "")]
    wild_rules = [rule for rule_id, rule in rule_by_id.items() if "text.wild" in rule_text.get(rule_id, "")]
    data_rules = [rule for rule_id, rule in rule_by_id.items() if "data.custom" in rule_text.get(rule_id, "")]

    if len(keep_rules) != 1 or len(wild_rules) != 1 or len(data_rules) != 1:
        fail(f"unexpected rule strings: {rule_text}")

    keep_rule = keep_rules[0]
    if not keep_rule.is_keep or keep_rule.rule_matched_count == 0:
        fail("KEEP rule did not preserve keep/match metadata")

    for rule in (keep_rules + wild_rules + data_rules):
        if rule.output_section_id and rule.rule_id not in output_rule_ids:
            fail(f"rule {rule.rule_id} is not indexed by its output section")
        if rule.rule_matched_count == 0:
            fail(f"rule {rule.rule_id} has no recorded matches")

    matched_rule_ids = {
        input_section.linker_script_rule_id
        for input_section in input_sections
        if input_section.linker_script_rule_id
    }
    for rule in (keep_rules + wild_rules + data_rules):
        if rule.rule_id not in matched_rule_ids:
            fail(f"no input section points at rule {rule.rule_id}")

    print(f"rules={len(rules)} output_rule_refs={len(output_rule_ids)}")
    print("rule metadata and input/output references are consistent")


if __name__ == "__main__":
    main()
