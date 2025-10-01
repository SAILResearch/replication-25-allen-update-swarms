


# Range and Bearing Specification

As we use the range and bearing implementation for communication, we are limited to send a max 10 byte signal each control step. We identified a specific use for each byte to represent a case in terms of int.
## Data Structure

| Byte Index | Possible Inputs | Description                                                                                                          |
|------------|-----------------|----------------------------------------------------------------------------------------------------------------------|
| 0          | 0, 1, 2         | **Type**<br> - `0`: Null<br> - `1`: Footbot<br> - `2`: Eyebot                                                        |
| 1          | 0, 1, 2         | **Sender/Receiver/Communicator**<br> - `0`: Sender<br> - `1`: Receiver<br> - `2`: Communicator(relaying information) |
| 2          | -               | **Version Number**<br> - This byte contains the version number being transmitted.                                    |
| 3          | 0, 1, 2         | **Data Type**<br> - `0`: Data<br> - `1`: Request<br> - `2`: Acknowledgment (ACK)                                     |
| 4          | -               | **Actual Data**<br> - This byte contains the packet being transmitted.                                               |
| 5          | 0, 1, 2         | **Convergence Status**<br> - `0`: Not Converged<br> - `1`: Waiting<br> - `2`: Converged                              |
| 6          | -               | **Group ID**<br> - This byte identifies the group to which the drone belongs.                                        |
| 7          | -               | **Self-ID in Group**<br> - This byte identifies the drone within the group.                                          |
| 9          | -               | **Robot ID**<br> - This byte identifies the specific drone.                                                          |

## Example Usage

### Example 1: Updater Sending Data
- **Byte 0**: `1` (Footbot)
- **Byte 1**: `0` (Sender)
- **Byte 2**: `1` (Version 1.0)
- **Byte 3**: `0` (Data)
- **Byte 4**: `123` (Actual Data)

### Example 2: Requesting Data
- **Byte 0**: `1` (Footbot)
- **Byte 1**: `1` (Receiver)
- **Byte 2**: `1` (Version 1.0)
- **Byte 3**: `1` (Request)
- **Byte 4**: `123` (Requesting page 123)
- **Byte 6**: `5` (Group ID)
- **Byte 7**: `3` (Self-ID in Group)

### Example 3: Acknowledgment (ACK)
- **Byte 0**: `2` (Eyebot)
- **Byte 1**: `1` (Receiver)
- **Byte 2**: `1` (Version 1.0)
- **Byte 3**: `2` (ACK)
- **Byte 4**: `123` (ACK 123 is received)
- **Byte 6**: `5` (Group ID)

