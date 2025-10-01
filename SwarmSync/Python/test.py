import torch
import torchvision.transforms as transforms
from PIL import Image
from squeezenet import SqueezeNet

# Load model
device = torch.device("cuda" if torch.cuda.is_available() else "cpu")
model = SqueezeNet(num_classes=4)
model.load_state_dict(torch.load("/root/ARGoS/wip-24-allen-update-swarms/Models/modelv1.pth", weights_only=True))
model.to(device)
model.eval()

# Image preprocessing
transform = transforms.Compose([
    transforms.Resize((224, 224)),
    transforms.ToTensor(),
    transforms.Normalize(mean=[0.485, 0.456, 0.406], std=[0.229, 0.224, 0.225])
])

# Load image
image_path = "/root/ARGoS/wip-24-allen-update-swarms/data/cloudy.jpg"  # Replace with test image path
image = Image.open(image_path)
image = transform(image).unsqueeze(0).to(device)

# Prediction
with torch.no_grad():
    output = model(image)
    predicted_class = output.argmax(dim=1).item()
classes = {0: "cloudy", 1: "foggy", 2: "rainy",3: "sunny"}
print(f"Predicted Class: {classes.get(predicted_class)}")
