import torch



def create_patch(old_model_path, new_model_path, patch_path):
    """
    Create a patch file containing the differences between two .pth model files.

    Args:
        old_model_path (str): Path to the old model file.
        new_model_path (str): Path to the new model file.
        patch_path (str): Path to save the generated patch file.
    """
    # Load models
    old_state_dict = torch.load(old_model_path, map_location=torch.device('cpu'))
    new_state_dict = torch.load(new_model_path, map_location=torch.device('cpu'))

    patch = {}

    # Find differences
    for key in new_state_dict:
        if key not in old_state_dict:
            # New layer added
            patch[key] = new_state_dict[key]
        elif old_state_dict[key].shape != new_state_dict[key].shape:
            # Shape changed, store the full new tensor
            patch[key] = new_state_dict[key]
        elif not torch.equal(new_state_dict[key], old_state_dict[key]):
            # Same shape but different weights
            patch[key] = new_state_dict[key] - old_state_dict[key]

    # Save patch
    torch.save(patch, patch_path)
    print(f"Patch created and saved to {patch_path}")


def apply_patch(base_model_path, patch_path, updated_model_path):
    """
    Apply a patch file to an old model file to create an updated model.

    Args:
        base_model_path (str): Path to the base model file.
        patch_path (str): Path to the patch file.
        updated_model_path (str): Path to save the updated model file.
    """
    # Load base model and patch
    base_state_dict = torch.load(base_model_path, map_location=torch.device('cpu'))
    patch = torch.load(patch_path, map_location=torch.device('cpu'))

    # Apply patch
    for key in patch:
        if key in base_state_dict and base_state_dict[key].shape == patch[key].shape:
            # Apply weight update if shapes match
            base_state_dict[key] += patch[key]
        else:
            # Directly replace the layer if it is new or has changed shape
            base_state_dict[key] = patch[key]

    # Save updated model
    torch.save(base_state_dict, updated_model_path)
    print(f"Updated model saved to {updated_model_path}")


if __name__ == "__main__":
    old_model = "Models/Base.pth"
    new_model = "Models/Full.pth"
    patch_file = "Patch/Full.pth"
    updated_model = "Models/updated_model.pth"
    create_patch(old_model, new_model, patch_file)
    apply_patch(old_model, patch_file, updated_model)
