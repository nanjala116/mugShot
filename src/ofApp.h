#pragma once

#include "MemoryPool.h" // Include our custom MemoryPool header
#include "ofMain.h"
#include "ofxOpenCv.h"

class ofApp : public ofBaseApp {

public:
	// Core lifecycle
	void setup() override;
	void update() override;
	void draw() override;
	void exit() override;

	// Event handlers
	void keyPressed(int key) override;
	void keyReleased(int key) override;
	void mouseMoved(int x, int y) override;
	void mouseDragged(int x, int y, int button) override;
	void mousePressed(int x, int y, int button) override;
	void mouseReleased(int x, int y, int button) override;
	void mouseScrolled(int x, int y, float scrollX, float scrollY) override;
	void mouseEntered(int x, int y) override;
	void mouseExited(int x, int y) override;
	void windowResized(int w, int h) override;
	void dragEvent(ofDragInfo dragInfo) override;
	void gotMessage(ofMessage msg) override;

	// OpenCV-related members
	ofVideoGrabber cam;
	ofxCvColorImage colorImg;
	ofxCvGrayscaleImage grayImg;
	ofxCvHaarFinder haarFinder;

	// Custom Memory Management for Detections
	MemoryPool<Detection> detectionPool; // Our custom memory pool for Detection objects
	std::vector<Detection *> currentDetections; // Pointers to Detection objects managed by the pool

	// Image loading members
	ofImage loadedImage; // To hold the static image
	bool useCamera; // Flag to switch between camera and image
};
