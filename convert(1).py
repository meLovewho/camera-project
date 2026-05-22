#!/usr/bin/env python3
# -*- coding: utf-8 -*-

import os
import sys
import subprocess

IMU_DIR = "imu"
VIDEO_DIR = "video"

# Scale parameters (From original configuration)
tscale_val = 0.000001
gscale_val = 0.01745329252 * 1000.0 / 32768.0
ascale_val = 0.001 * 4000 / 32768.0

def process_imu_csv(name, tscale=0.001, gscale=0.00122173047, ascale=0.00048828125):
    input_csv = os.path.join(IMU_DIR, name + ".csv")
    output_csv = os.path.join(IMU_DIR, name + "_fixed.csv")

    if not os.path.exists(input_csv):
        print(f"[-] Error: IMU file not found: {input_csv}")
        return False

    # Read with fallback encoding to avoid syntax errors
    try:
        with open(input_csv, "r", encoding="utf-8") as f:
            lines = f.readlines()
    except Exception:
        with open(input_csv, "r", encoding="gbk") as f:
            lines = f.readlines()

    clean_lines = []
    for line in lines:
        line_str = line.strip()
        if not line_str:
            continue
        if "timestamp" in line_str or "gyro" in line_str or "accel" in line_str:
            continue
        if "GYROFLOW" in line_str or "version" in line_str:
            continue
        clean_lines.append(line_str)

    # Write Gyroflow standard header
    with open(output_csv, "w", encoding="utf-8") as f:
        f.write("GYROFLOW IMU LOG\n")
        f.write("version,1.3\n")
        f.write("id,custom_logger_name\n")
        f.write("orientation,YxZ\n")
        f.write("note,development_test\n")
        f.write("fwversion,FIRMWARE_0.1.0\n")
        f.write("timestamp,1644159993\n")
        f.write("vendor,potatocam\n")
        f.write(f"videofilename,{name}_fixed.mp4\n")
        f.write("lensprofile,potatocam/potatocam_mark1_prime_7_5mm_4k\n")
        f.write("lens_info,wide\n")
        f.write("frame_readout_time,15.23\n")
        f.write("frame_readout_direction,0\n")
        f.write(f"tscale,{tscale}\n")
        f.write(f"gscale,{gscale}\n")
        f.write(f"ascale,{ascale}\n")
        f.write("t,gx,gy,gz,ax,ay,az\n")

        for line in clean_lines:
            f.write(line + "\n")

    print(f"[+] IMU header injected successfully: {output_csv}")
    return True


def fix_video_mp4(name):
    input_file = os.path.join(VIDEO_DIR, name + ".mp4")
    output_file = os.path.join(VIDEO_DIR, name + "_fixed.mp4")

    if not os.path.exists(input_file):
        print(f"[-] Error: Video file not found: {input_file}")
        return False

    cmd = [
        "ffmpeg",
        "-y",
        "-i", input_file,
        "-c", "copy",
        output_file
    ]

    try:
        subprocess.run(
            cmd,
            check=True,
            stdout=subprocess.DEVNULL,
            stderr=subprocess.DEVNULL
        )
        print(f"[+] Video index fixed successfully: {output_file}")
        return True
    except subprocess.CalledProcessError:
        print(f"[-] Error: FFmpeg failed to process video: {name}")
        return False


def convert_all():
    if not os.path.exists(IMU_DIR) or not os.path.exists(VIDEO_DIR):
        print("[-] Error: Missing 'imu' or 'video' directory!")
        return

    imu_names = {
        os.path.splitext(f)[0]
        for f in os.listdir(IMU_DIR)
        if f.lower().endswith(".csv") and not f.endswith("_fixed.csv")
    }

    video_names = {
        os.path.splitext(f)[0]
        for f in os.listdir(VIDEO_DIR)
        if f.lower().endswith(".mp4") and not f.endswith("_fixed.mp4")
    }

    common_names = sorted(imu_names & video_names)

    if not common_names:
        print("[-] Scan finished: No matching original [ .mp4 + .csv ] pairs found.")
        return

    print(f"[=>] Start batch conversion: Found {len(common_names)} pair(s) to fix...")

    for name in common_names:
        print(f"\n========== Processing: {name} ==========")
        imu_ok = process_imu_csv(name, tscale_val, gscale_val, ascale_val)
        video_ok = fix_video_mp4(name)

        if imu_ok and video_ok:
            print(f"[??] Done! Pair [{name}] processed successfully!")
        else:
            print(f"[-] Warning: Pair [{name}] failed or incomplete.")


if __name__ == "__main__":
    convert_all()