/**
 * @file hamburger.c
 * @author Lucas Ricciardi
 * @date [Current Date]
 * @brief A playful and educational Linux Character Device Driver (Chardev)
 *
 * This module registers a device named "hamburger" that initially outputs
 * ASCII art and subsequently acts as a simple read/write buffer. It is designed
 * to illustrate the basic concepts of kernel module loading, device registration,
 * and standard file operations (open, close, read, write).
 */

#include <linux/kernel.h> // Standard kernel definitions and printk
#include <linux/module.h> // Core header for loading LKM into the kernel
#include <linux/init.h>   // For module_init() and module_exit() macros
#include <linux/fs.h>     // For the file_operations structure
#include <asm/uaccess.h>  /* for copy_to_user, used in read/write operations */
#include <asm/errno.h>    // For error codes like -EBUSY, -EFAULT
#include <linux/cdev.h>   // For character device structure and functions (cdev_init, cdev_add)
#include <linux/device.h> // For device and class creation (device_create, class_create)

// --- Module Metadata ---
MODULE_DESCRIPTION("Hamburger: A fun character device driver that outputs ASCII art and acts as a small buffer.");
MODULE_AUTHOR("Lucas Ricciardi");
MODULE_LICENSE("GPL"); // Required for most kernel functionality

// --- Constants ---
#define SUCCESS 0
#define BUF_LEN 11           ///< The maximum size of the internal buffer. User writes are truncated to this size.
#define DEV_NAME "hamburger" ///< The name of the device file in /dev/
#define CLASS_NAME "Hamburger_Class" ///< The name of the device class in /sys/class/

// --- Function Prototypes ---
int hamburger_init(void);
void hamburger_release(void);

// Device driver operations prototypes
static int hamburger_open(struct inode *inode, struct file *file);
static int hamburger_close(struct inode *inode, struct file *file);
static ssize_t hamburger_read(struct file *file, char __user *buf, size_t count, loff_t *ppos);
static ssize_t hamburger_write(struct file *, const char *, size_t, loff_t *);

/**
 * @brief Structure to hold all device-specific data.
 */
struct hamburger_data
{
    struct cdev cdev;      ///< Character device structure
    char buffer[BUF_LEN];  ///< Internal buffer to store user-written data
    ssize_t size;          ///< Not explicitly used for tracking stored size in this version, but good for future expansion.
    dev_t dev_num;         ///< Major/Minor number allocated for the device
    struct class *class;   ///< Device class for /sys/class entries
    struct device *device; ///< Device structure for /dev/hamburger entry
};

// --- Global Variables ---
/**
 * @brief Simple concurrency flag. 0 = Closed, 1 = Open. Used to prevent multiple processes from opening the device.
 */
static int dev_open = 0; 

struct hamburger_data dev; ///< The single instance of our device's data structure

/**
 * @brief Initial ASCII art data to be read by the user on first access.
 */
char data[] =
    "                                                         \n"
    "  _    _                 _                               \n"
    " | |  | |               | |                              \n"
    " | |__| | __ _ _ __ ___ | |__  _   _ _ __ __ _  ___ _ __ \n"
    " |  __  |/ _` | '_ ` _ \\| '_ \\| | | | '__/ _` |/ _ \\ '__|\n"
    " | |  | | (_| | | | | | | |_) | |_| | | | (_| |  __/ |   \n"
    " |_|  |_|\\__,_|_| |_| |_|_.__/ \\__,_|_|  \\__, |\\___|_|   \n"
    "                                          __/ |          \n"
    "                                         |___/           \n";

size_t data_size = sizeof(data); ///< Size of the initial ASCII art data array (including the null terminator)

// --- Function Prototypes ---
// ... (Your original prototypes remain here)

/**
 * @brief Maps user-space system calls to kernel functions.
 */
static struct file_operations fops = {
    .owner = THIS_MODULE,      ///< Prevents module from being unloaded while operations are in progress
    .read = hamburger_read,    ///< The function for read() system call
    .write = hamburger_write,  ///< The function for write() system call
    .open = hamburger_open,    ///< The function for open() system call
    .release = hamburger_close ///< The function for close() system call
};

/********************************************************************************
 * Kernel Functions
 ********************************************************************************/

/**
 * @brief Initializes and registers the character device driver.
 *
 * This function performs the necessary steps to make the device available:
 * 1. Allocates a major/minor number.
 * 2. Creates a device class (for /sys/class).
 * 3. Creates the device node (/dev/hamburger) using the class.
 * 4. Initializes and adds the cdev structure to the kernel.
 *
 * @return 0 on success, or a negative error code on failure.
 */
int hamburger_init(void)
{
    int retVal = alloc_chrdev_region(&dev.dev_num, 0, 1, DEV_NAME);

    if (retVal < 0)
    {
        printk(KERN_ALERT "Registering the character device failed with %d\n", retVal);
        return retVal;
    }

    dev.class = class_create(CLASS_NAME);
    if (IS_ERR(dev.class))
    {
        retVal = PTR_ERR(dev.class);
        unregister_chrdev_region(dev.dev_num, 1);
        return retVal;
    }

    dev.device = device_create(dev.class, NULL, dev.dev_num, NULL, DEV_NAME);
    if (IS_ERR(dev.device))
    {
        retVal = PTR_ERR(dev.device);
        class_destroy(dev.class);
    }

    cdev_init(&dev.cdev, &fops);
    dev.cdev.owner = THIS_MODULE;

    retVal = cdev_add(&dev.cdev, dev.dev_num, 1);
    if (retVal < 0)
    {
        printk(KERN_ALERT "cdev_add failed with %d\n", retVal);
        device_destroy(dev.class, dev.dev_num);
    }

    printk(KERN_INFO "HAMBURGER registered. Device available at '/dev/hamburger'\n");

    return 0; // Success
}

/**
 * @brief Cleans up and unregisters the character device driver.
 *
 * This function performs the reverse of the initialization:
 * 1. Removes the cdev structure.
 * 2. Destroys the device node.
 * 3. Destroys the device class.
 * 4. Frees the major/minor number.
 */
void hamburger_release(void)
{
    cdev_del(&dev.cdev);
    device_destroy(dev.class, dev.dev_num);
    class_destroy(dev.class);
    unregister_chrdev_region(dev.dev_num, 1);

    printk(KERN_INFO "Module 'hamburger' unloaded and released.\n");
}

/********************************************************************************
 * Device Driver Functions
 ********************************************************************************/

/**
 * @brief Handles the open() system call on /dev/hamburger.
 *
 * Implements a single-open restriction using the global `dev_open` flag.
 *
 * @param inode Pointer to the inode structure of the device.
 * @param file Pointer to the file structure representing the open file.
 * @return 0 on success, or -EBUSY if the device is already open.
 */
static int hamburger_open(struct inode *inode, struct file *file)
{
    if (dev_open)
        return -EBUSY; // Device or resource busy

    dev_open = 1; 

    file->private_data = &dev;

    printk(KERN_INFO "HAMBURGER has been accessed.\n");

    return SUCCESS;
}

/**
 * @brief Handles the close() or release() system call on /dev/hamburger.
 *
 * Clears the `dev_open` flag.
 *
 * @param inode Pointer to the inode structure of the device.
 * @param file Pointer to the file structure.
 * @return 0 on success.
 */
static int hamburger_close(struct inode *inode, struct file *file)
{
    dev_open = 0; // Mark the device as closed
    return 0;
}

/**
 * @brief Handles the read() system call on /dev/hamburger.
 *
 * Initially reads the static ASCII art. After a write operation, this function 
 * would typically be updated to read the user-written data from `dev.buffer`.
 * The current implementation reads from the static `data` buffer.
 *
 * @param file Pointer to the file structure.
 * @param buf Pointer to the user-space buffer to copy data into.
 * @param count The maximum number of bytes to read.
 * @param ppos Pointer to the current file position offset.
 * @return The number of bytes read and copied to user space, 0 for EOF, or negative error code.
 */
static ssize_t hamburger_read(struct file *file, char __user *buf, size_t count, loff_t *ppos)
{
    ssize_t bytes_to_copy; 

    if (*ppos >= data_size)
        return 0;

    bytes_to_copy = min(count, data_size - *ppos);

    if (copy_to_user(buf, data + *ppos, bytes_to_copy))
    {
        return -EFAULT; // Bad address
    }

    *ppos += bytes_to_copy;

    return bytes_to_copy;
}

/**
 * @brief Handles the write() system call on /dev/hamburger.
 *
 * Accepts data from user-space and saves it into the internal `dev.buffer`.
 * Data is truncated if it exceeds BUF_LEN. This mimics simple storage.
 *
 * @param file Pointer to the file structure.
 * @param buf Pointer to the user-space buffer containing the data to write.
 * @param count The number of bytes the user is attempting to write.
 * @param ppos Pointer to the current file position offset (used as offset into internal buffer).
 * @return The number of bytes successfully written/consumed, or a negative error code.
 */
static ssize_t hamburger_write(struct file *file, const char __user *buf, size_t count, loff_t *ppos)
{
    // Calculate the amount of data we can safely write into the remaining buffer space.
    ssize_t len = min(sizeof(dev.buffer) - *ppos, count);

    if (len <= 0) {
        printk(KERN_WARNING "Hamburger: Buffer full or write length invalid.\n");
        return 0;
    }

    // Copy data from user-space (buf) to kernel-space (dev.buffer)
    if (copy_from_user(dev.buffer + *ppos, buf, len))
        return -EFAULT;

    // Advance the file position
    *ppos += len;
    
    printk(KERN_INFO "Hamburger: Wrote %zd bytes to the internal buffer.\n", len);
    
    return len;
}

// --- Module Entry/Exit Points ---
module_init(hamburger_init);
module_exit(hamburger_release);