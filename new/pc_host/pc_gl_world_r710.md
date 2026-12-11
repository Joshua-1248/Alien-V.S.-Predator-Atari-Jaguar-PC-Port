# R710 OpenGL foreground dirty rectangles

For a successful cached foreground upload with the same bounds and dimensions,
compare every row exactly, locate changed pixel extents, and upload only the
bounding dirty rectangle. Clearing a transparent hole is treated as a change.
Changed bounds or dimensions force a full rectangle upload. No cache baseline
is committed on a failed upload. No shader or native rendering behavior changes.
The R704 fixture checks four sparse changes (including transparent clears and
multi-row edits), exactly 56 bytes versus 32768 or 193040 bytes for the old
full-box method. Both compilers pass the existing focused suite. No third-party
code copied; existing licenses and driver dependencies unchanged.
