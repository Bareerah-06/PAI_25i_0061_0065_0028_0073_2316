
import requests
import os
import time
from datetime import datetime

# Camera address
camera_url = "http://192.168.18.198/capture"

# Folder to save images
save_folder = "/home/maheen187/crack_detection_project/input_images"
os.makedirs(save_folder, exist_ok=True)

print("Starting camera capture...")
print("Press Ctrl+C to stop.")

try:
    while True:
        start_time = time.time()

        try:
            response = requests.get(camera_url, timeout=10)
            response.raise_for_status()

            if "image/jpeg" in response.headers.get("Content-Type", ""):
                filename = datetime.now().strftime("image_%Y%m%d_%H%M%S_%f.jpg")
                filepath = os.path.join(save_folder, filename)

                with open(filepath, "wb") as file:
                    file.write(response.content)

                print("Saved:", filename)
            else:
                print("Camera did not return a JPEG image.")

        except requests.RequestException as error:
            print("Camera error:", error)

        # Aim for one capture per second
        elapsed = time.time() - start_time
        time.sleep(max(0, 1 - elapsed))

except KeyboardInterrupt:
    print("\nCamera capture stopped.")
