import os
import sys


def split_pth_file(file_path, output_dir="split_files_full", num_parts=240):
    os.makedirs(output_dir, exist_ok=True)

    with open(file_path, "rb") as f:
        data = f.read()

    part_size = len(data) // num_parts
    remainder = len(data) % num_parts

    for i in range(num_parts):
        part_data = data[i * part_size: (i + 1) * part_size]

        if i == num_parts - 1:
            part_data += data[(i + 1) * part_size:]

        part_filename = os.path.join(output_dir, f"{i:03}")
        with open(part_filename, "wb") as part_file:
            part_file.write(part_data)

    print(f"Split completed. {num_parts} parts saved in '{output_dir}'")


split_pth_file("Patch/Full.pth")
