from flask import Flask, request, jsonify
from flask_cors import CORS
import cv2
import mediapipe as mp
import numpy as np
import base64
import traceback

app = Flask(__name__)
CORS(app, resources={r"/*": {"origins": "*"}})  # Allow all origins

# Initialize MediaPipe Hands
mp_hands = mp.solutions.hands
hands = mp_hands.Hands(
    static_image_mode=True,
    max_num_hands=2,
    min_detection_confidence=0.5,
    min_tracking_confidence=0.5
)

def count_fingers(hand_landmarks, handedness):
    """
    Count the number of extended fingers
    """
    # Finger tip and PIP (proximal interphalangeal) landmark indices
    finger_tips = [
        mp_hands.HandLandmark.THUMB_TIP,
        mp_hands.HandLandmark.INDEX_FINGER_TIP,
        mp_hands.HandLandmark.MIDDLE_FINGER_TIP,
        mp_hands.HandLandmark.RING_FINGER_TIP,
        mp_hands.HandLandmark.PINKY_TIP
    ]

    finger_pips = [
        mp_hands.HandLandmark.THUMB_IP,
        mp_hands.HandLandmark.INDEX_FINGER_PIP,
        mp_hands.HandLandmark.MIDDLE_FINGER_PIP,
        mp_hands.HandLandmark.RING_FINGER_PIP,
        mp_hands.HandLandmark.PINKY_PIP
    ]

    finger_count = 0
    landmarks = hand_landmarks.landmark

    # Check each finger
    for i, (tip, pip) in enumerate(zip(finger_tips, finger_pips)):
        if i == 0:  # Thumb - special case
            # For thumb, check if tip is to the right/left of IP joint
            thumb_tip = landmarks[tip]
            thumb_ip = landmarks[pip]
            thumb_mcp = landmarks[mp_hands.HandLandmark.THUMB_MCP]

            # Check if thumb is extended based on handedness
            if handedness == "Right":
                if thumb_tip.x < thumb_ip.x:
                    finger_count += 1
            else:  # Left hand
                if thumb_tip.x > thumb_ip.x:
                    finger_count += 1
        else:  # Other fingers
            # Check if fingertip is above PIP joint (finger is extended)
            if landmarks[tip].y < landmarks[pip].y:
                finger_count += 1

    return finger_count

def decode_image(image_data):
    """
    Decode base64 image data
    """
    try:
        # Remove the data URL prefix if present
        if ',' in image_data:
            image_data = image_data.split(',')[1]

        # Decode base64
        img_bytes = base64.b64decode(image_data)
        nparr = np.frombuffer(img_bytes, np.uint8)
        img = cv2.imdecode(nparr, cv2.IMREAD_COLOR)

        return img
    except Exception as e:
        print(f"Error decoding image: {str(e)}")
        raise

@app.route('/detect', methods=['POST', 'OPTIONS'])
def detect_hand():
    # Handle preflight request
    if request.method == 'OPTIONS':
        response = jsonify({'status': 'ok'})
        response.headers.add('Access-Control-Allow-Origin', '*')
        response.headers.add('Access-Control-Allow-Headers', 'Content-Type')
        response.headers.add('Access-Control-Allow-Methods', 'POST')
        return response

    try:
        print("Received detection request")
        data = request.get_json()

        if not data:
            print("No JSON data received")
            return jsonify({'error': 'No JSON data provided'}), 400

        image_data = data.get('image')

        if not image_data:
            print("No image in request")
            return jsonify({'error': 'No image provided'}), 400

        print("Decoding image...")
        # Decode the image
        img = decode_image(image_data)

        if img is None:
            print("Failed to decode image")
            return jsonify({'error': 'Failed to decode image'}), 400

        print(f"Image decoded successfully: {img.shape}")

        # Convert BGR to RGB
        img_rgb = cv2.cvtColor(img, cv2.COLOR_BGR2RGB)

        # Process the image
        print("Processing image with MediaPipe...")
        results = hands.process(img_rgb)

        response = {
            'hand_detected': False,
            'finger_count': 0,
            'hands': []
        }

        if results.multi_hand_landmarks and results.multi_handedness:
            response['hand_detected'] = True
            print(f"Detected {len(results.multi_hand_landmarks)} hand(s)")

            # Process each detected hand
            for hand_landmarks, handedness in zip(results.multi_hand_landmarks, results.multi_handedness):
                hand_label = handedness.classification[0].label
                fingers = count_fingers(hand_landmarks, hand_label)

                print(f"Hand: {hand_label}, Fingers: {fingers}")

                response['hands'].append({
                    'handedness': hand_label,
                    'finger_count': fingers
                })

            # For simplicity, return the finger count of the first hand
            response['finger_count'] = response['hands'][0]['finger_count']
        else:
            print("No hands detected")

        return jsonify(response)

    except Exception as e:
        print(f"Error in detect_hand: {str(e)}")
        traceback.print_exc()
        return jsonify({'error': str(e)}), 500

@app.route('/health', methods=['GET'])
def health_check():
    return jsonify({'status': 'ok', 'message': 'Hand detection server is running'})

@app.route('/', methods=['GET'])
def index():
    return jsonify({
        'status': 'running',
        'endpoints': {
            '/health': 'GET - Health check',
            '/detect': 'POST - Detect hands and count fingers'
        }
    })

if __name__ == '__main__':
    print("=" * 50)
    print("Starting Hand Detection Server...")
    print("Server will run on http://localhost:5000")
    print("Health check: http://localhost:5000/health")
    print("=" * 50)
    app.run(host='0.0.0.0', port=5000, debug=True, threaded=True)