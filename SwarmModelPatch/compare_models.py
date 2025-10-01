import torch
import numpy as np
import matplotlib.pyplot as plt


def load_model(path):
    """ Load a PyTorch model file (.pth) and return the state dictionary. """
    model = torch.load(path, map_location=torch.device('cpu'))
    if isinstance(model, dict) and 'state_dict' in model:
        model = model['state_dict']
    return model


def compare_models(model1_path, model2_path):
    """ Compare two PyTorch models and print parameter differences. """
    model1 = load_model(model1_path)
    model2 = load_model(model2_path)

    keys1 = set(model1.keys())
    keys2 = set(model2.keys())

    if keys1 != keys2:
        print("Models have different sets of parameters!")
        print("Keys only in model1:", keys1 - keys2)
        print("Keys only in model2:", keys2 - keys1)
        return

    identical_params = []
    different_params = []
    total_weights = 0
    changed_weights = 0
    changable_weights = 0
    for key in model1.keys():
        param1 = model1[key].cpu().numpy()
        param2 = model2[key].cpu().numpy()

        if np.array_equal(param1, param2):
            identical_params.append(key)
        else:
            different_params.append(key)

    print(f"Identical parameters ({len(identical_params)}):", identical_params)
    print(f"Different parameters ({len(different_params)}):", different_params)

    # Compute and print detailed differences
    try:
        for key in identical_params:
            param = model1[key].cpu().numpy()
            param = np.abs(param)
            total_weight = np.sum(param >= 0)
            total_weights += total_weight
        for key in different_params:
            param1 = model1[key].cpu().numpy()
            param2 = model2[key].cpu().numpy()
            diff = np.abs(param1 - param2)
            max_diff = np.max(diff)
            mean_diff = np.mean(diff)
            num_different_weights = np.sum(diff > 0)
            num_weights = np.sum(diff >= 0)
            total_weights += num_weights
            changable_weights += num_weights
            changed_weights += num_different_weights
            print(f"\nParameter: {key}")
            print(f"  Max Difference: {max_diff}")
            print(f"  Mean Difference: {mean_diff}")
            print(f"  Number of different weights: {num_different_weights}")
            print(f"  Total number of weights: {num_weights}")

    except ValueError:
        print("last layer unknown: changing from 4 classes to 5 classes")

    print(f"  Total number of weights in model: {total_weights}")
    print(f"  Weights changed in model: {changed_weights}")
    print(f"  Changable weights in model: {changable_weights}")


if __name__ == "__main__":
    model1_path = "Models/Base.pth"
    model2_path = "Models/6_freeze.pth"
    compare_models(model1_path, model2_path)
