import torch
import os
import torchvision.transforms as transforms
from PIL import Image
from squeezenet import SqueezeNet

# Define paths
test_dir = "data_test_v1"  # Test dataset directory

model_path = "Models/Full.pth"  # Path to saved model
# Set device
device = torch.device("cuda" if torch.cuda.is_available() else "cpu")

# Load trained model (Ensure it matches training num_classes)
num_classes = 5  # Adjust to match your dataset
model = SqueezeNet(num_classes=num_classes)
model.load_state_dict(torch.load(model_path))
model.to(device)
model.eval()

# Define image transformations (Resize, Normalize)
transform = transforms.Compose([
    transforms.Resize((224, 224)),
    transforms.ToTensor(),
    transforms.Normalize(mean=[0.485, 0.456, 0.406], std=[0.229, 0.224, 0.225])
])

# Get class names from test folder structure
class_names = sorted(os.listdir(test_dir))

# Initialize counters
total_images = 0
correct_predictions = 0
prev_images = 0
prev_predictions = 0
# Process each class in test dataset
for class_folder in class_names:
    class_path = os.path.join(test_dir, class_folder)

    # Check if it's a directory
    if os.path.isdir(class_path):
        print(f"\n Testing class: {class_folder}")
        prev_images = total_images
        prev_predictions = correct_predictions
        # Process each image in the class folder
        for img_name in os.listdir(class_path):
            img_path = os.path.join(class_path, img_name)

            if img_name.lower().endswith(('.png', '.jpg', '.jpeg')):
                # Open and preprocess image
                image = Image.open(img_path).convert("RGB")
                image = transform(image).unsqueeze(0).to(device)

                # Make prediction
                with torch.no_grad():
                    output = model(image)
                    predicted_idx = output.argmax(dim=1).item()
                    predicted_class = class_names[predicted_idx]

                # Count total and correct predictions
                total_images += 1
                if predicted_class == class_folder:
                    correct_predictions += 1
        print(f"\n Accuracy: {((correct_predictions - prev_predictions) / (total_images - prev_images)) * 100}%")

# Calculate accuracy
accuracy = (correct_predictions / total_images) * 100

print("\n **Test Set Results**")
print(f"Total Images Tested: {total_images}")
print(f"Correct Predictions: {correct_predictions}")
print(f"Accuracy: {accuracy:.2f}%")

print("\n All test images processed successfully!")
