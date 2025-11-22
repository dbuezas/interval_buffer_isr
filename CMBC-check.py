#!/usr/bin/env python3
import json
import subprocess
import sys
import time
from datetime import datetime

start_t = time.time()
print(datetime.now())

def run_cbmc() -> str:
    params = [
      "--cpp11",
      "CMBC-check.cpp",
      # "--function", "simulate_isr",

      "--no-standard-checks",                # disable default checks (more information in manpage)
      # "--bounds-check",                      # enable array bounds checks (default on)
      "--no-bounds-check",                   # disable array bounds checks
      # "--pointer-check",                     # enable pointer checks (default on)
      "--no-pointer-check",                  # disable pointer checks
      # "--memory-leak-check",                 # enable memory leak checks
      # "--memory-cleanup-check",              # enable memory cleanup checks
      "--div-by-zero-check",                 # enable division by zero checks on integers (default on)
      # "--float-div-by-zero-check",           # enable division by zero checks on floating-point numbers (default off)
      # "--no-div-by-zero-check",              # disable division by zero checks
      "--signed-overflow-check",             # enable signed arithmetic over- and underflow checks (default on)
      # "--no-signed-overflow-check",          # disable signed arithmetic over- and underflow checks
      "--unsigned-overflow-check",           # enable arithmetic over- and underflow checks
      # "--pointer-overflow-check",            # enable pointer arithmetic over- and underflow checks
      "--conversion-check",                  # check whether values can be represented after type cast
      "--undefined-shift-check",             # check shift greater than bit-width (default on)
      # "--no-undefined-shift-check",          # disable check for shift greater than bit-width
      # "--float-overflow-check",              # check floating-point for +/-Inf
      # "--nan-check",                         # check floating-point for NaN
      # "--enum-range-check",                  # checks that all enum type expressions have values in the enum range
      # "--pointer-primitive-check",           # checks that all pointers in pointer primitives are valid or null (default on)
      "--no-pointer-primitive-check",        #  disable checks that all pointers in pointer primitives are valid or null
      # "--retain-trivial-checks",             # include checks that are trivially true
      # "--error-label label",                 # check that label label is unreachable
      # "--no-built-in-assertions",            # ignore assertions in built-in library
      # "--no-assertions",                     # ignore user assertions
      # "--no-assumptions",                    # ignore user assumptions
      # "--assert-to-assume",                  # convert user assertions to assumptions
      # "--cover CC",                          # create test-suite with coverage criterion CC, where CC is one of assertion[s], assume[s], branch[es], condition[s], cover, ecision[s], location[s], or mcdc
      # "--cover-failed-assertions",           # do not stop coverage checking at failed assertions (this is the default for --cover assertions)
      # "--show-test-suite",                   # print test suite for coverage criterion (requires --cover)
      # "--mm MM",                             # memory consistency model for concurrent programs (default: sc)
      # "--malloc-may-fail",                   # allow malloc calls to return a null pointer
      "--no-malloc-may-fail",                # disable potential malloc failure
      # "--malloc-fail-assert",                # set malloc failure mode to assert-then-assume
      # "--malloc-fail-null",                  # set malloc failure mode to return null
      # "--string-abstraction",                # track C string lengths and zero-termination
      # "--dfcc-debug-lib",                    # enable debug assertions in the cprover contracts library
      # "--dfcc-simple-invalid-pointer-model", #  use simplified invalid pointer model in the cprover contracts library (faster, unsound)
      # "--full-slice",                        # run full slicer (experimental)
      
      "--reachability-slice-fb",             # remove instructions that cannot appear on a trace from entry point through a property
      "--drop-unused-functions",             # drop functions trivially unreachable from main function
      "--slice-formula",                      # remove assignments unrelated to property

      "--unwinding-assertions",
      "--unwind", "7", # must be >MAX_POS to fit the execution loop and >FRAMES to fit the planning loop
      "--arch", "armel", # arm little-endian
      "--compact-trace",
      # "--trace",
      # "--beautify",
    #   "--stop-on-fail", # TODO: fix parser for this
      "--json-ui", 
    ]

    print("time cbmc " + " ".join(params))

    res = subprocess.run(
        ["cbmc"] + params,
        capture_output=True,
        text=True
    )

    # Pass CBMC stderr through
    if res.stderr:
        sys.stderr.write(res.stderr)

    if not res.stdout:
        print("CBMC produced no JSON output on stdout", file=sys.stderr)
        sys.exit(res.returncode or 1)

    print(res.stdout)
    return res.stdout


def main():
    raw = run_cbmc().strip()
    if not raw:
        return

    try:
        root = json.loads(raw)
    except Exception as e:
        print("Failed to parse CBMC JSON:", e, file=sys.stderr)
        sys.exit(1)

    if not isinstance(root, list):
        print("Expected top-level JSON array from CBMC --json-ui", file=sys.stderr)
        sys.exit(1)

    for entry in root:

        if entry.get("messageType") == "ERROR":
            loc = entry.get("sourceLocation", {}) or {}
            file = loc.get("file", "<unknown>")
            line = loc.get("line", "0")
            print(f"{file}:{line}:0:1000 error[CBMC/{line}.err]: {entry.get('messageText')}")

        result = entry.get("result")
        # if not result or not isinstance(result, list):
        #     continue
        if result:
            for r in result:
                process(r)
        else:
            process(entry)

def process(r):
    # Merge trace values, overwriting duplicates
    var_map = {}            
    for t in r.get("trace", []):
        if (
            t.get("assignmentType") == "variable"
            and t.get("lhs")
            and t.get("value", {}).get("data") is not None
        ):
            var_map[t["lhs"]] = t["value"]["data"]

    trace = [f"{lhs} = {val}" for lhs, val in sorted(var_map.items())]

    loc = r.get("sourceLocation", {}) or {}
    file = loc.get("file", "<unknown>")
    line = loc.get("line", "0")
    pragma = "\t".join(loc.get("pragma", []))

    if r.get("status") == "SUCCESS":
        print(f"{file}:{line}:1000:1000 info[CBMC/{line}]: ✅")
        print(f"{file}:{line}:1000:1000 info[CBMC/{line}.property]: {r.get('property')}")
        print(f"{file}:{line}:1000:1000 info[CBMC/{line}.pragma]: {pragma}")
    else:
        print(f"{file}:{line}:0:1000 error[CBMC/{line}]: {r.get('description')}")

    for i, t in enumerate(trace):
        print(f"VAR: [CBMC/{line}.{i}]: {t}")

if __name__ == "__main__":
    main()
    print(time.time() - start_t, "s")
