#!/usr/bin/env python3
import argparse
import os
import shutil
import subprocess
import sys
from pathlib import Path
from urllib.parse import urlsplit


def find_vlc():
    configured_path = os.environ.get("VLC_PATH")
    if configured_path:
        executable = shutil.which(configured_path)
        if executable:
            return executable, Path(executable).name.lower().startswith("cvlc")
        candidate = Path(configured_path).expanduser()
        if candidate.is_file():
            return str(candidate), candidate.name.lower().startswith("cvlc")
        raise FileNotFoundError(
            f"VLC_PATH does not point to a VLC executable: {configured_path}"
        )

    for name in ("cvlc", "vlc"):
        executable = shutil.which(name)
        if executable:
            return executable, name == "cvlc"

    if sys.platform == "darwin":
        candidates = (
            Path("/Applications/VLC.app/Contents/MacOS/VLC"),
            Path.home() / "Applications/VLC.app/Contents/MacOS/VLC",
        )
    elif os.name == "nt":
        candidates = tuple(
            Path(base) / "VideoLAN" / "VLC" / "vlc.exe"
            for base in (
                os.environ.get("ProgramFiles"),
                os.environ.get("ProgramFiles(x86)"),
                os.environ.get("LOCALAPPDATA"),
            )
            if base
        )
    else:
        candidates = ()

    for candidate in candidates:
        if candidate.is_file():
            return str(candidate), False

    raise FileNotFoundError(
        "VLC is required. Install VLC and add `vlc` or `cvlc` to PATH, "
        "or set VLC_PATH to its executable."
    )


def main():
    default_video = Path(__file__).resolve().parent / "sample.mp4"
    parser = argparse.ArgumentParser(description="Stream a video over RTSP.")
    parser.add_argument(
        "video",
        nargs="?",
        default=str(default_video),
        metavar="VIDEO",
        help="video file path or media URL (default: sample.mp4)",
    )
    video = parser.parse_args().video

    is_windows_drive = (
        len(video) >= 3 and video[1] == ":" and video[2] in ("/", "\\")
    )
    if not urlsplit(video).scheme or is_windows_drive:
        video_path = Path(video).expanduser()
        if not video_path.is_file():
            print(f"Error: video file not found: {video}", file=sys.stderr)
            return 1
        video = str(video_path)

    try:
        executable, is_cvlc = find_vlc()
    except FileNotFoundError as error:
        print(f"Error: {error}", file=sys.stderr)
        return 127

    command = [executable]
    if not is_cvlc:
        command.extend(("--intf", "dummy"))
    command.extend(
        (
            video,
            "--sout=#rtp{sdp=rtsp://:8554/stream}",
            "--sout-keep",
            "--loop",
        )
    )

    try:
        return subprocess.run(command, check=False).returncode
    except OSError as error:
        print(f"Error: could not start VLC: {error}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    sys.exit(main())
