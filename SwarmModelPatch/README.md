# SwarmModelPatch

## Overview
This directory contains the implementation for SwarmModelPatch

---

# Directory Structure

This repository is organized into the following directories and files:

---

## Data
Contains the training datasets used for model training and updates.

1. **Data_v1**  
   - Directory: `data_train_v1/`  
   - Description: Training data for the first version of the model.  

2. **Data_v2**  
   - Directory: `data_train_v2/`  
   - Description: Training data for the updated version of the model.  

---

## Models
- Directory: `Models/`  
- Description: Contains all model files used in the paper.  

---

## Patches
- Directory: `Patch/`  
- Description: Contains patches generated and applied during the model update process.  

---

## Scripts
Contains all executable scripts for training, updating, patching, and verification.

1. **Training**  
   - File: `train.py`  
   - Description: Trains a model using `data_train_v1`.  

2. **Model Update**  
   - File: `model_update.py`  
   - Description: Trains an updated model using `data_train_v2` and the model produced by `train.py`.  

3. **Patching**  
   - File: `patch.py`  
   - Description:  
     - `create_patch`: Generates a patch by computing the difference between two model versions.  
     - `apply_patch`: Applies a patch to a model to produce an updated version.  

4. **Bandwidth Adjustment**  
   - File: `split_file.py`  
     - Description: Splits a patch file into smaller packets for efficient transfer.  
   - File: `combine_files.py`  
     - Description: Combines packets into a single patch file.  

5. **Replay Buffer**  
   - File: `replay_buffer.py`  
   - Description: Generates `data_train_v2` from `data_train_v1` by partitioning the training data.  

6. **Verification**  
   - File: `test_all.py`  
     - Description: Tests the accuracy of models using a test set.  
   - File: `compare_models.py`  
     - Description: Compares two models and outputs the number of changed weights.  
---

## License
This project is licensed under MIT License. See the `LICENSE` file for more details.

---

