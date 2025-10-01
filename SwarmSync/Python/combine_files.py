import os

def recombine_pth_file(output_file, input_dir="/root/ARGoS/wip-24-allen-update-swarms/Patch/split_files", num_parts=64):
    with open(output_file, "wb") as output_f:
        for i in range(num_parts):
            part_filename = os.path.join(input_dir, f"{i:03}")
            with open(part_filename, "rb") as part_f:
                output_f.write(part_f.read())

    print(f"Recombination completed. Output saved as '{output_file}'")


recombine_pth_file("/root/ARGoS/wip-24-allen-update-swarms/Patch/patch.pth")
