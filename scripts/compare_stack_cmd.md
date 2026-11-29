# Comparing BACnet-Arduino with Upstream

The `compare_stack.py` script helps keep the BACnet-Arduino stack aligned with upstream by identifying file differences and merging upstream updates while preserving selected Arduino-specific modifications.

The following commands assume you have a local copy of the upstream repository and the BACnet-Arduino repository.
Replace `[UPSTREAM PATH]` and `[BACnet-Arduino PATH]` with the local directory paths where the upstream bacnet-stack repository and BACnet-Arduino library are located, respectively.

## Compare files

Compare the upstream stack against BACnet-Arduino, showing differences for tracked files and opening them for review.

```cmd
python .\scripts\compare_stack.py compare --baseline "[UPSTREAM PATH]\bacnet-stack-master\bacnet-stack-master" --arduino "[BACnet-Arduino PATH]\Bacnet-stack" --open-tracked
```

## Merge upstream updates

Merge updated upstream files into BACnet-Arduino, excluding files that contain Arduino-specific modifications.

Use `--protect` for each file that must be preserved.

```cmd
python .\scripts\compare_stack.py merge --baseline "[UPSTREAM PATH]\bacnet-stack-master\bacnet-stack-master" --arduino "[BACnet-Arduino PATH]\Bacnet-stack" --protect "basic/object/device.c" --protect "config.h"
```

## Manually compare edited files

For files that have been modified in the Arduino port, use VS Code's diff view to review the upstream and Arduino versions side by side.

```cmd
code --diff "[UPSTREAM PATH]\bacnet-stack-master\bacnet-stack-master\src\bacnet\basic\object\schedule.c" "[BACnet-Arduino PATH]\Bacnet-stack\src\ports\arduino\schedule.c"
```