#!/usr/bin/env python3

# Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
# SPDX-License-Identifier: BSD-3-Clause-Clear

import argparse
import re
from pathlib import Path


def require(condition, message):
    if not condition:
        raise AssertionError(message)


def load_module():
    import DMFXPy

    return DMFXPy


def string_at(strings, index, field_name):
    require(0 <= index < len(strings),
            f"{field_name} string id {index} is outside string table size {len(strings)}")
    return strings[index]


def output_section_name(strings, output_sections, output_section_id):
    require(0 <= output_section_id < len(output_sections),
            f"output section id {output_section_id} is outside output section table size {len(output_sections)}")
    section = output_sections[output_section_id]
    return string_at(strings, section.output_section_name_id,
                     f"outputSections[{output_section_id}].output_section_name_id")


def check_python_api(map_file):
    DMFXPy = load_module()
    map_file = str(map_file)
    strings = DMFXPy.load_map_strings(map_file)
    segments = DMFXPy.load_segments(map_file)
    output_sections = DMFXPy.load_output_sections(map_file)

    require(len(segments) >= 2, f"expected at least 2 segments, got {len(segments)}")

    name_to_segment = {}
    for idx, segment in enumerate(segments):
        segment_name = string_at(strings, segment.segment_name_id,
                                 f"segments[{idx}].segment_name_id")
        name_to_segment[segment_name] = segment

    require("A" in name_to_segment, "missing segment A")
    require("B" in name_to_segment, "missing segment B")

    segment_a = name_to_segment["A"]
    segment_b = name_to_segment["B"]

    require(segment_a.segment_type == 1,
            f"segment A type expected PT_LOAD(1), got {segment_a.segment_type}")
    require(segment_b.segment_type == 2,
            f"segment B type expected PT_DYNAMIC(2), got {segment_b.segment_type}")
    require(segment_a.segment_permissions != 0, "segment A has empty permissions")
    require(segment_b.segment_permissions != 0, "segment B has empty permissions")

    output_names_a = {
        output_section_name(strings, output_sections, output_section_id)
        for output_section_id in segment_a.output_section_id
    }
    output_names_b = {
        output_section_name(strings, output_sections, output_section_id)
        for output_section_id in segment_b.output_section_id
    }

    require(".dynamic" in output_names_a,
            "segment A is missing .dynamic output section mapping")
    require(output_names_b == {".dynamic"},
            f"segment B output sections expected only .dynamic, got {sorted(output_names_b)}")

    dynamic_section = None
    for output_section in output_sections:
        name = string_at(strings, output_section.output_section_name_id,
                         "output section name")
        if name == ".dynamic":
            dynamic_section = output_section
            break

    require(dynamic_section is not None, "missing .dynamic output section record")
    require(len(dynamic_section.segment_id) >= 2,
            f".dynamic segment_id list expected >=2 entries, got {len(dynamic_section.segment_id)}")

    dynamic_segment_names = set()
    for segment_id in dynamic_section.segment_id:
        require(0 <= segment_id < len(segments),
                f".dynamic references out-of-range segment_id {segment_id}")
        dynamic_segment_names.add(
            string_at(strings, segments[segment_id].segment_name_id,
                      f"segments[{segment_id}].segment_name_id")
        )

    require({"A", "B"}.issubset(dynamic_segment_names),
            f".dynamic should reference A and B, got {sorted(dynamic_segment_names)}")

    print(
        "check-python-api ok: segment_count="
        f"{len(segments)} dynamic_segment_names={sorted(dynamic_segment_names)}"
    )


def extract_query_segment_records(text):
    field_pattern = re.compile(r"^\s*([a-z_]+)\s*:\s*(.*?)\s*$")
    in_segments = False
    current_segment = None
    records = {}
    segment_count = None

    for raw_line in text.splitlines():
        if "Map Segments" in raw_line:
            in_segments = True
            current_segment = None
            continue
        if in_segments and "Map Output Section Paddings" in raw_line:
            break
        if not in_segments:
            continue

        field_match = field_pattern.match(raw_line)
        if not field_match:
            continue

        key, value = field_match.group(1), field_match.group(2)
        if key == "segment_count":
            segment_count = int(value, 0)
            continue
        if key == "segment_name":
            current_segment = value
            records[current_segment] = {}
            continue

        if current_segment is not None:
            records[current_segment][key] = value

    require(segment_count is not None, "dmfx-query missing segment_count")
    return segment_count, records


def check_dmfx_query(query_file):
    query_text = Path(query_file).read_text(encoding="utf-8")
    segment_count, records = extract_query_segment_records(query_text)

    require(segment_count >= 2,
            f"dmfx-query segment_count expected >=2, got {segment_count}")
    require("A" in records, "dmfx-query missing segment A record")
    require("B" in records, "dmfx-query missing segment B record")

    type_name_a = records["A"].get("segment_type_name", "")
    type_name_b = records["B"].get("segment_type_name", "")
    require(type_name_a == "PT_LOAD",
            f"segment A type expected PT_LOAD, got {type_name_a!r}")
    require(type_name_b == "PT_DYNAMIC",
            f"segment B type expected PT_DYNAMIC, got {type_name_b!r}")

    output_names_a = records["A"].get("output_section_names", "")
    output_names_b = records["B"].get("output_section_names", "")
    require(".dynamic" in output_names_a,
            f"segment A output_section_names missing .dynamic: {output_names_a!r}")
    require(".dynamic" in output_names_b,
            f"segment B output_section_names missing .dynamic: {output_names_b!r}")

    print(
        "check-dmfx-query ok: segment_count="
        f"{segment_count} segment_names={sorted(records.keys())}"
    )


def main():
    parser = argparse.ArgumentParser(
        description="Check DMFX SegmentInfo map/query correctness.")
    subparsers = parser.add_subparsers(dest="command", required=True)

    python_parser = subparsers.add_parser("check-python-api")
    python_parser.add_argument("map_file")

    query_parser = subparsers.add_parser("check-dmfx-query")
    query_parser.add_argument("query_file")

    args = parser.parse_args()
    if args.command == "check-python-api":
        check_python_api(args.map_file)
    else:
        check_dmfx_query(args.query_file)


if __name__ == "__main__":
    main()
