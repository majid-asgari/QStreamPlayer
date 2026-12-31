# QStreamPlayer

The decoder has no Qt dependency. It writes converted RGBA pixels into a
caller-provided `VideoFrame` buffer; the Qt-side `QImageVideoFrame` adapter
allocates a `QImage` buffer and exposes it through that interface. The image
provider wraps the same buffer, avoiding an extra pixel copy between decoding
and display.