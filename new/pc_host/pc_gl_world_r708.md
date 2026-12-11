# R708: exact runtime CRY conversion table reuse

The fixed Jaguar TOM CRY conversion uses only constant color tables and the
16-bit input word. On POSIX hosts initialize one process-local 256 KiB table
with pthread_once using the existing converter; copy it to the caller's own
buffer. No aliasing, disk persistence, mutable color state or third-party code.
Invalid parameters are rejected as before. Windows retains the original fill.
The OpenGL and Vulkan source-world builders retain the complete CPU comparison
and all existing per-frame color effects, including QCONV. No protected source
changes, independent GPU sprite rendering, or complete CPU bypass.

Reproduction: AUDIT/R708/cry-cache-test.sh CC SOURCE BASELINE OUTPUT_DIR.
