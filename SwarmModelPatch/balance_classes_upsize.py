import os
import shutil
import random
import cv2
import numpy as np
from collections import Counter
from torchvision import transforms
from PIL import Image


def augment_image(image_path):
    """Apply augmentation suitable for SqueezeNet."""
    image = Image.open(image_path).convert('RGB')
    transform = transforms.Compose([
        transforms.RandomResizedCrop(224),
        transforms.RandomHorizontalFlip(),
        transforms.ColorJitter(brightness=0.2, contrast=0.2, saturation=0.2, hue=0.1),
        transforms.RandomRotation(10),
    ])
    return transform(image)


def upsize_dataset(input_folder, output_folder):
    train_path = os.path.join(input_folder, 'train')
    test_path = os.path.join(input_folder, 'test')
    val_path = os.path.join(input_folder, 'val')
    output_train_path = os.path.join(output_folder, 'train')
    output_test_path = os.path.join(output_folder, 'test')
    output_val_path = os.path.join(output_folder, 'val')

    for dataset_type, input_path, output_path in [('train', train_path, output_train_path),
                                                  ('test', test_path, output_test_path),
                                                  ('val', val_path, output_val_path)]:
        if not os.path.exists(output_path):
            os.makedirs(output_path)

        # Get class names and their counts
        class_counts = {}
        for class_name in os.listdir(input_path):
            class_folder = os.path.join(input_path, class_name)
            if os.path.isdir(class_folder):
                images = os.listdir(class_folder)
                class_counts[class_name] = len(images)

        # Find the largest class size
        max_class_size = max(class_counts.values())
        print(f"Upsizing {dataset_type}: Largest class size = {max_class_size}")

        # Create upsampled dataset
        for class_name, count in class_counts.items():
            class_folder = os.path.join(input_path, class_name)
            output_class_folder = os.path.join(output_path, class_name)

            if not os.path.exists(output_class_folder):
                os.makedirs(output_class_folder)

            images = os.listdir(class_folder)

            # Copy existing images first
            for img in images:
                src = os.path.join(class_folder, img)
                dst = os.path.join(output_class_folder, img)
                shutil.copy2(src, dst)

            # Augment images if needed
            while len(os.listdir(output_class_folder)) < max_class_size:
                img = random.choice(images)
                src = os.path.join(class_folder, img)
                aug_img = augment_image(src)

                # Save augmented image
                new_img_name = f"aug_{len(os.listdir(output_class_folder))}_{img}"
                aug_img.save(os.path.join(output_class_folder, new_img_name))

        print(f"Upsized {dataset_type} dataset created at {output_path}")


if __name__ == "__main__":
    random.seed(42)
    input_folder = "data"
    output_folder = "data_balanced_upsize"
    upsize_dataset(input_folder, output_folder)