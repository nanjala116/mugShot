#include "ofApp.h"

//--------------------------------------------------------------
void ofApp::setup() {
	ofSetWindowTitle("MugShot - Face Detection");
	ofSetFrameRate(30);

	// --- Configuration ---
	// Set to true to use webcam, false to use a static image
	useCamera = true;
	// If using static image, specify path here
	std::string imagePath = "resources/images/test_image.jpg"; // MAKE SURE THIS PATH IS CORRECT AND IMAGE EXISTS

	// Setup camera if enabled
	if (useCamera) {
		cam.setDeviceID(0);
		cam.setDesiredFrameRate(30);
		cam.initGrabber(640, 480);
		// Allocate OpenCV images based on camera resolution
		colorImg.allocate(cam.getWidth(), cam.getHeight());
		grayImg.allocate(cam.getWidth(), cam.getHeight());
	} else {
		// Load static image if camera is disabled
		if (loadedImage.load(imagePath)) {
			std::cout << "[ofApp] Loaded image: " << imagePath << std::endl;
			// Allocate OpenCV images based on loaded image dimensions
			colorImg.allocate(loadedImage.getWidth(), loadedImage.getHeight());
			grayImg.allocate(loadedImage.getWidth(), loadedImage.getHeight());
		} else {
			std::cerr << "[ofApp] Error: Could not load image: " << imagePath << ". Falling back to camera." << std::endl;
			useCamera = true; // Fallback to camera if image fails to load
			cam.setDeviceID(0);
			cam.setDesiredFrameRate(30);
			cam.initGrabber(640, 480);
			colorImg.allocate(cam.getWidth(), cam.getHeight());
			grayImg.allocate(cam.getWidth(), cam.getHeight());
		}
	}

	// Load Haar cascade (included in openFrameworks addons/ofxOpenCv/data)
	haarFinder.setup("haarcascade_frontalface_default.xml");

	// Initialize our custom memory pool for detections
	detectionPool = MemoryPool<Detection>(100); // Enough space for 100 potential faces
	currentDetections.reserve(100);
}

//--------------------------------------------------------------
void ofApp::update() {
	// 1. Deallocate previous frame/image detections back to the pool
	for (auto * detPtr : currentDetections) {
		detPtr->~Detection(); // Explicitly call destructor for objects in pool
		detectionPool.deallocate(detPtr);
	}
	currentDetections.clear(); // Clear the vector of pointers

	// 2. Get new frame/image data
	bool newFrameReady = false;
	if (useCamera) {
		cam.update();
		newFrameReady = cam.isFrameNew();
	} else {
		// For static image, we only process it once, or on demand (e.g., key press)
		// For simplicity, we'll re-process it every update loop if not using camera
		// In a real app, you'd only process static image once or on a trigger.
		newFrameReady = true;
	}

	if (newFrameReady) {
		// Set OpenCV image from source
		if (useCamera) {
			colorImg.setFromPixels(cam.getPixels());
		} else {
			colorImg.setFromPixels(loadedImage.getPixels());
		}

		grayImg = colorImg; // convert to grayscale
		haarFinder.findHaarObjects(grayImg); // detect faces

		// 3. Allocate new detections from our custom pool
		for (unsigned int i = 0; i < haarFinder.blobs.size(); i++) {
			void * mem = detectionPool.allocate();
			if (mem) {
				// Use placement new to construct the Detection object in the pooled memory
				Detection * newDet = new (mem) Detection(
					haarFinder.blobs[i].boundingRect.x,
					haarFinder.blobs[i].boundingRect.y,
					haarFinder.blobs[i].boundingRect.width,
					haarFinder.blobs[i].boundingRect.height);
				currentDetections.push_back(newDet);
			} else {
				std::cerr << "[ofApp] Warning: Detection pool exhausted for this frame!" << std::endl;
				break;
			}
		}
	}
}

//--------------------------------------------------------------
void ofApp::draw() {
	ofSetColor(255);
	if (useCamera) {
		cam.draw(0, 0);
	} else {
		loadedImage.draw(0, 0);
	}

	// Draw detected faces using our custom-managed detections
	ofNoFill();
	ofSetColor(ofColor::red);
	for (const auto * det : currentDetections) {
		ofDrawRectangle(det->x, det->y, det->width, det->height);
	}

	// Show count and active allocations from pool
	ofSetColor(255);
	ofDrawBitmapString("Faces detected: " + ofToString(currentDetections.size()), 20, 20);
	ofDrawBitmapString("Pool active allocations: " + ofToString(detectionPool.getActiveAllocations()), 20, 40);

	// Add instructions for switching
	ofDrawBitmapString("Press 'c' to toggle Camera/Image", 20, ofGetHeight() - 40);
	ofDrawBitmapString("Press 's' for Screenshot", 20, ofGetHeight() - 20);
}

//--------------------------------------------------------------
void ofApp::exit() {
	cam.close();
}

//--------------------------------------------------------------
void ofApp::keyPressed(int key) {
	if (key == 's') {
		ofSaveScreen("screenshot_" + ofGetTimestampString() + ".png");
	} else if (key == 'c') {
		useCamera = !useCamera;
		std::cout << "[ofApp] Switched to " << (useCamera ? "Camera" : "Image") << " mode." << std::endl;
		// Re-initialize camera/image if switching
		if (useCamera) {
			cam.initGrabber(640, 480);
			colorImg.allocate(cam.getWidth(), cam.getHeight());
			grayImg.allocate(cam.getWidth(), cam.getHeight());
		} else {
			// Reload the image to ensure it's ready
			std::string imagePath = "resources/images/test_image.jpg"; // MAKE SURE THIS PATH IS CORRECT AND IMAGE EXISTS
			if (loadedImage.load(imagePath)) {
				colorImg.allocate(loadedImage.getWidth(), loadedImage.getHeight());
				grayImg.allocate(loadedImage.getWidth(), loadedImage.getHeight());
			} else {
				std::cerr << "[ofApp] Error: Could not load image: " << imagePath << ". Staying in Camera mode." << std::endl;
				useCamera = true; // Stay in camera mode if image fails to load
			}
		}
		// Clear previous detections when switching modes
		for (auto * detPtr : currentDetections) {
			detPtr->~Detection();
			detectionPool.deallocate(detPtr);
		}
		currentDetections.clear();
	}
}

//--------------------------------------------------------------
void ofApp::keyReleased(int key) { }
void ofApp::mouseMoved(int x, int y) { }
void ofApp::mouseDragged(int x, int y, int button) { }
void ofApp::mousePressed(int x, int y, int button) { }
void ofApp::mouseReleased(int x, int y, int button) { }
void ofApp::mouseScrolled(int x, int y, float scrollX, float scrollY) { }
void ofApp::mouseEntered(int x, int y) { }
void ofApp::mouseExited(int x, y) { }
void ofApp::windowResized(int w, int h) { }
void ofApp::gotMessage(ofMessage msg) { }
void ofApp::dragEvent(ofDragInfo dragInfo) { }
