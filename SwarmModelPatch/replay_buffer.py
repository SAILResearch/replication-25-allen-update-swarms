import os
import shutil
import random


def select_and_copy_images(source_dir, target_dir, sample_ratio=0.4, exclude_class='snowy'):
    if not os.path.exists(target_dir):
        os.makedirs(target_dir)

    for class_name in os.listdir(source_dir):
        class_path = os.path.join(source_dir, class_name)
        if not os.path.isdir(class_path):
            continue

        target_class_path = os.path.join(target_dir, class_name)
        os.makedirs(target_class_path, exist_ok=True)

        images = [f for f in os.listdir(class_path) if os.path.isfile(os.path.join(class_path, f))]

        if class_name == exclude_class:
            selected_images = images  # Keep all images
        else:
            selected_images = random.sample(images, int(len(images) * sample_ratio))

        for img in selected_images:
            shutil.copy(os.path.join(class_path, img), os.path.join(target_class_path, img))


if __name__ == "__main__":
    source_directory = "data_train_v1"
    target_directory = "data_train_v2"
    select_and_copy_images(source_directory, target_directory)