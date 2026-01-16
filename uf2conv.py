Import("env")
import os
import shutil

def copy_uf2_to_bootloader(source, target, env):
    """Copy the UF2 file to the bootloader drive after building."""
    firmware_zip = str(target[0])
    firmware_dir = os.path.dirname(firmware_zip)
    
    # Convert zip to uf2 using adafruit-nrfutil
    uf2_file = os.path.join(firmware_dir, "firmware.uf2")
    
    # Use adafruit-nrfutil to convert the zip to uf2
    nrfutil = env.get("UPLOADER")
    if nrfutil and os.path.exists(firmware_zip):
        print(f"Converting {firmware_zip} to UF2 format...")
        ret = env.Execute(f'"{nrfutil}" dfu genpkg --dev-type 0x0052 --application "{firmware_zip}" "{uf2_file}"')
        
        # Look for bootloader drive
        drives = []
        for letter in "DEFGHIJKLMNOPQRSTUVWXYZ":
            drive = f"{letter}:\\"
            if os.path.exists(drive):
                try:
                    volume_label = os.popen(f'vol {letter}:').read()
                    if "FTHR840BOOT" in volume_label or "FEATHERBOOT" in volume_label:
                        drives.append(drive)
                except:
                    pass
        
        if drives and os.path.exists(uf2_file):
            for drive in drives:
                dest = os.path.join(drive, "firmware.uf2")
                print(f"Copying firmware to {dest}")
                shutil.copy(uf2_file, dest)
                print("Upload complete! Board will reset automatically.")
        else:
            print("Note: Bootloader drive not found. Double-tap RESET button and try again.")

env.AddPostAction("$BUILD_DIR/${PROGNAME}.zip", copy_uf2_to_bootloader)
