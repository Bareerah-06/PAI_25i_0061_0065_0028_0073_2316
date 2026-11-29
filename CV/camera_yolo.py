
import requests
import cv2
import time
import os
from datetime import datetime
from ultralytics import YOLO

# Project folders
BASE = "/home/maheen187/crack_detection_project"
INPUT = os.path.join(BASE, "input_images")
OUTPUT = os.path.join(BASE, "outputs")

os.makedirs(INPUT, exist_ok=True)
os.makedirs(OUTPUT, exist_ok=True)

# Camera and YOLO model
CAMERA_URL = "http://172.19.124.114/capture"
MODEL_PATH = os.path.join(BASE, "models/crack_seg_yolov8n.pt")

print("Loading YOLO model...")
model = YOLO(MODEL_PATH)
print("Model loaded!")

print("Starting camera and crack detection...")
print("Press Q in the image window to stop.")

try:
    while True:
        start = time.time()

        try:
            # Capture image
            response = requests.get(CAMERA_URL, timeout=10)
            response.raise_for_status()

            # Convert received image into OpenCV format
            image_array = bytearray(response.content)
            frame = cv2.imdecode(
                __import__("numpy").frombuffer(image_array, dtype="uint8"),
                cv2.IMREAD_COLOR
            )

            if frame is None:
                print("Invalid camera image.")
                continue

            # Create unique filename
            timestamp = datetime.now().strftime("%Y%m%d_%H%M%S_%f")
            original_path = os.path.join(INPUT, f"image_{timestamp}.jpg")
            output_path = os.path.join(OUTPUT, f"result_{timestamp}.jpg")

            # Save original image
            cv2.imwrite(original_path, frame)

            # Run YOLO detection
            results = model.predict(frame, verbose=False)

            # Get image with detection annotations
            annotated = results[0].plot()

            # Save detection result
            cv2.imwrite(output_path, annotated)

            # Count detected cracks/objects
            count = len(results[0].boxes)
            print(f"Saved image | Detected objects: {count}")

            # Display result
            cv2.imshow("YOLO Crack Detection", annotated)

            if cv2.waitKey(1) & 0xFF == ord("q"):
                break

        except requests.RequestException as error:
            print("Camera connection error:", error)

        except Exception as error:
            print("Processing error:", error)

        # Aim for one cycle per second
        elapsed = time.time() - start
        time.sleep(max(0, 1 - elapsed))

except KeyboardInterrupt:
    print("Detection stopped.")

finally:
    cv2.destroyAllWindows()
