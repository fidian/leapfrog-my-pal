LeapFrog My Pal Software
========================

Command-line tools for Linux that read and wipe the flash memory of a LeapFrog My Pal plush toy (Scout or Violet) over USB. Use them to remove a child's name and preferences before giving the toy away, or to look at the audio files stored in it.

* `read_flash` copies the flash memory to a file.
* `wipe_flash` erases it.

This is based on [an article](https://bobcopeland.com/blog/2011/07/my-pal-scsi/) by Robert Copeland. It was used on real toys in 2014. The 2026 cleanup sends the same commands, but was only tested against a simulated device.


Compile
-------

You need Linux, `make` and a C compiler.

```sh
git clone https://github.com/fidian/leapfrog-my-pal.git
cd leapfrog-my-pal
make
```

`make test` runs the tests, which do not need a toy.


Finding My Pal
--------------

Plug in Scout or Violet and use `dmesg` to see what device yours shows up as.  Here's some relevant information from my system.  The important part is finding the device.  Mine was `/dev/sg2`.

```
[2623464.997717] usb 2-1.2: new full-speed USB device number 105 using ehci-pci
[2623465.093078] usb 2-1.2: New USB device found, idVendor=0f63, idProduct=0d00
[2623465.093090] usb 2-1.2: New USB device strings: Mfr=1, Product=2, SerialNumber=0
[2623465.093096] usb 2-1.2: Product: My Pal Scout    
[2623465.093101] usb 2-1.2: Manufacturer: Leapfrog
[2623465.093668] usb-storage 2-1.2:1.0: USB Mass Storage device detected
[2623465.093836] scsi40 : usb-storage 2-1.2:1.0
[2623466.095154] scsi 40:0:0:0: Direct-Access     Leapfrog My Pal Scout     1.00 PQ: 0 ANSI: 0
[2623466.098988] sd 40:0:0:0: Attached scsi generic sg2 type 0
[2623466.101368] sd 40:0:0:0: [sdb] Test WP failed, assume Write Enabled
[2623466.103422] sd 40:0:0:0: [sdb] Asking for cache data failed
[2623466.103431] sd 40:0:0:0: [sdb] Assuming drive cache: write through
[2623466.114365] sd 40:0:0:0: [sdb] Test WP failed, assume Write Enabled
[2623466.118105] sd 40:0:0:0: [sdb] Asking for cache data failed
[2623466.118112] sd 40:0:0:0: [sdb] Assuming drive cache: write through
[2623466.118117] sd 40:0:0:0: [sdb] Attached SCSI disk
```

In case you are curious, this was Scout.  Violet's IDs are like this.

```
[2625677.991370] usb 2-1.2: new full-speed USB device number 108 using ehci-pci
[2625678.086874] usb 2-1.2: New USB device found, idVendor=0f63, idProduct=0018
[2625678.086886] usb 2-1.2: New USB device strings: Mfr=1, Product=2, SerialNumber=0
[2625678.086893] usb 2-1.2: Product: My Pal Scout    
[2625678.086898] usb 2-1.2: Manufacturer: Leapfrog
```


Reading My Pal
--------------

Pass the device name. The binary data is written to stdout and status information to stderr. Root access is needed because these are vendor-specific commands.

```sh
sudo ./read_flash /dev/sg2 > flash_memory.bin
```

The result is 61,440 bytes: addresses 0x1000 through 0xFFFF. The exit code is 1 if any part could not be read; those bytes are 0xFF in the output. The child's name is visible in the dump. The audio is apparently 4 bit, highly compressed, and possibly in a different byte order.


Wiping My Pal
-------------

**There is no undo.** Save a copy with `read_flash` first.

```sh
sudo ./wipe_flash /dev/sg2
```

The program asks the device for its name and stops if that does not start with "Leapfrog My Pal". Scout answers this way. If your toy is refused, check the device name, then use `sudo ./wipe_flash --force /dev/sg2`.

Afterwards every byte should be 0xFF, which is what the toy uses for empty memory. This takes minutes because each request seems to time out, so the program can't tell whether a page was wiped. Run `read_flash` again to check.


Other Methods Of Wiping My Pal
------------------------------

I've been told that you can take the battery cover off and use a paperclip or a pin.  Hold it in the tiny hole for 10 seconds and you will hear a bark.  That will reset your animal.  Mine did not have any pins.

When you use the [LeapFrog Connect] software you are supposed to press Control + Shift + R.  When you do that a window opens and tells you to that the next time you plug in a device it shall get reset.  No matter how I tried I could not get the animal to forget my daughter's name.  I tried multiple wipes, plugging it in while the window was up, restarting the software, etc.  Customer support did not help.

Another person got this advice from customer support:  "In your LeapFrog Connect profile, click on the profile name under the device, and then 'settings' and 'reset.'"  Unfortunately that does not exist as an option for myself nor the other person seeking assistance.



License
-------

[MIT](LICENSE.md)


[LeapFrog Connect]: https://www.leapfrog.com/en-us/support/connect
