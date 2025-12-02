# 🍔 Hamburger

A Linux Kernel Module (LKM) created to explore the fundamentals of character device drivers. This device, `/dev/hamburger`, starts as a static ASCII art output and features basic storage capabilities.

**DISCLAIMER:** This project is for educational and experimental purposes only. Do not use this module on production systems.

## ✨ Features

  * **Character Device (Chardev):** Registers a simple character device at `/dev/hamburger`.

  * **Initial Output:** Reading the device initially prints a large ASCII art representation of the word "HAMBURGER."

  * **Concurrency Control:** Uses a simple `dev_open` flag to prevent multiple processes from opening the device simultaneously (`-EBUSY` error).

## 🛠️ Installation and Setup

### Prerequisites

You need a running Linux system with the kernel headers installed.
```
# For Debian/Ubuntu
sudo apt update
sudo apt install build-essential linux-headers-$(uname -r)

# For Arch
sudo pacman -S build-essential linux-headers-$(uname -r)

# For Fedora/RHEL/CentOS
sudo dnf install kernel-devel
```

### Build and Load

1.  **Clone the Repository:**

    ```
    git clone https://github.com/LR-CP/Hamburger.git
    cd hamburger
    ```

2.  **Compile the Module and Test Program:**
    The provided `Makefile` handles both the kernel module and the user-space test program (`main`).

    ```
    make all
    ```

3.  **Install/Load the Module:**
    This step loads the module into the kernel (`insmod`) and sets the correct permissions (`chmod 666`) so your user can read and write to the device without needing `sudo` every time.

    ```
    sudo make install
    ```

## 🚀 Usage

The device is now available at `/dev/hamburger`.

### 1\. Initial Read (ASCII Art)

The first read after loading the module prints the delicious ASCII art:
```
cat /dev/hamburger
```

**Expected Output:**
```
  _    _                 _                               
 | |  | |               | |                              
 | |__| | __ _ _ __ ___ | |__  _   _ _ __ __ _  ___ _ __ 
 |  __  |/ _` | '_ ` _ \ | '_ \ | | | '__/ _` |/ _ \ '__|
 | |  | | (_| | | | | | | |_) | |_| | | | (_| |  __/ |   
 |_|  |_|\\__,_|_| |_| |_|_.__/ \\__,_|_|  \\__, |\\___|_|   
                                          __/ |          
                                         |___/           
```

### 2\. Write Data

Write a custom message to the device. 
```
echo -n "Welcome!" > /dev/hamburger
```

### 3\. Read Saved Data

The device now returns a message.
```
cat /dev/hamburger
```

**Expected Output:**
```
  _    _                 _                               
 | |  | |               | |                              
 | |__| | __ _ _ __ ___ | |__  _   _ _ __ __ _  ___ _ __ 
 |  __  |/ _` | '_ ` _ \ | '_ \ | | | '__/ _` |/ _ \ '__|
 | |  | | (_| | | | | | | |_) | |_| | | | (_| |  __/ |   
 |_|  |_|\\__,_|_| |_| |_|_.__/ \\__,_|_|  \\__, |\\___|_|   
                                          __/ |          
                                         |___/           
```

### 4\. User-Space Test Program

The `main` program demonstrates opening the device for read/write, reading the initial art, writing a new buffer, and reading the new buffer back.
```
./main
```

## 🧹 Cleanup

To remove the module from the kernel:
```
sudo make uninstall
```

(You may also need to run `sudo rm /dev/hamburger` if the `device_destroy` call fails to clean up the node, though this is usually handled by `udev`).

## ✍️ TODO

Features/improvements to implement:

  * Using a kernel `mutex` instead of the simple `dev_open` flag.

  * Implementing an `ioctl` to change the ASCII art to different types of burgers.

  * Dynamically allocating the buffer size.