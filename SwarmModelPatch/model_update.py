import torch
import torch.nn as nn
import torch.optim as optim
from torchvision import datasets, transforms
from torch.utils.data import DataLoader
from squeezenet import SqueezeNet  # Custom SqueezeNet model

# Set device
device = torch.device("cuda" if torch.cuda.is_available() else "cpu")

# Load dataset (Only the new class)
transform = transforms.Compose([
    transforms.Resize((224, 224)),
    transforms.ToTensor(),
    transforms.Normalize(mean=[0.485, 0.456, 0.406], std=[0.229, 0.224, 0.225])
])

new_class_dataset = datasets.ImageFolder(root="data_new_balanced_upsize_reduced_train/", transform=transform)
new_class_loader = DataLoader(new_class_dataset, batch_size=32, shuffle=True)

# Load the previously trained model
old_num_classes = 4
new_num_classes = old_num_classes + 1  # Adding one more class

model = SqueezeNet(num_classes=old_num_classes)
model.load_state_dict(torch.load("Models/Base1.pth"))




# ✅ Freeze all layers except the classifier & last Fire module
# for name, param in model.named_parameters():
#     if not name.startswith("classifier") and not name.startswith("features.12")  :  # Last Fire module
#         param.requires_grad = False  # Freeze these layers



# # Retrieve the existing classifier layer
# old_classifier = model.classifier[1]
#
# # Get the weights and biases of the old classifier
# old_weights = old_classifier.weight.data
# old_bias = old_classifier.bias.data
#
# # Create new weights and biases with an additional class
# new_weights = torch.cat([old_weights, torch.randn(1, *old_weights.shape[1:]) * 0.01], dim=0)
# new_bias = torch.cat([old_bias, torch.zeros(1)], dim=0)
#
# # Create a new classifier layer with the updated number of classes
# new_classifier = nn.Conv2d(512, new_num_classes, kernel_size=1)
#
# # Assign the modified weights and biases to the new classifier
# new_classifier.weight = nn.Parameter(new_weights)
# new_classifier.bias = nn.Parameter(new_bias)
#
# # Replace the model's classifier with the new one
# model.classifier[1] = new_classifier
# Modify the classifier to accommodate the new class
model.classifier[1] = nn.Conv2d(512, new_num_classes, kernel_size=1)
model.to(device)

# Loss function and optimizer (Update only unfrozen parameters)
criterion = nn.CrossEntropyLoss()
optimizer = optim.Adam(filter(lambda p: p.requires_grad, model.parameters()), lr=0.0001)

# Training on new class
num_epochs = 11
for epoch in range(num_epochs):
    model.train()
    running_loss = 0.0

    for images, labels in new_class_loader:
        images, labels = images.to(device), labels.to(device)

        # Adjust labels for new class index
        labels = labels  # Shift index for new class

        optimizer.zero_grad()
        outputs = model(images)
        loss = criterion(outputs, labels)
        loss.backward()
        optimizer.step()

        running_loss += loss.item()

    print(f"Epoch [{epoch + 1}/{num_epochs}], Loss: {running_loss / len(new_class_loader):.4f}")

# Save updated model
torch.save(model.state_dict(), "Models/Full_3.pth")
print("\n✅ Incremental learning complete. Model updated with new class!")
