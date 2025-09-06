#pragma once

#include "ofMain.h"
#include "ofxdlib.h"

// Defines the different states of our game.
enum class GameState {
	ENROLL_PLAYER_1,
	ENROLL_PLAYER_2,
	GAMEPLAY,
	GAME_OVER
};

// The facial expressions our game can recognize.
enum class FacialExpression {
	NEUTRAL,
	SMILE,
	SURPRISE,
	WINK, // Added for cheat option
	UNKNOWN
};

// Stores the static profile for an enrolled player, including their "face fingerprint".
struct PlayerProfile {
	int id;
	ofColor color;
	dlib::matrix<float, 0, 1> descriptor; // The 128-d facial descriptor.

	// Game-specific data
	FacialExpression requiredExpression = FacialExpression::SMILE;
	float score = 0;
};

// Stores the dynamic data for a face detected in the live video frame.
struct LivePlayer {
	int id = -1; // -1 means "Unknown"
	ofRectangle box;
	FacialExpression currentExpression = FacialExpression::NEUTRAL;
};

class ofApp : public ofBaseApp {
public:
	void setup() override;
	void update() override;
	void draw() override;
	void keyPressed(int key) override;

private:
	// --- Helper Methods ---
	void initializeCamera();
	bool processEnrollmentPhoto(const ofImage & photo, int playerID);
	FacialExpression classifyExpression(const dlib::full_object_detection & landmarks);
	void resetGame();

	// --- dlib Models ---
	dlib::shape_predictor landmark_predictor;
	dlib::frontal_face_detector face_detector;
	dlib::facerec_v1 face_recognizer;

	// --- Core App Members ---
	ofVideoGrabber cam;
	ofImage p1_photo, p2_photo; // To display the captured mugshots

	// --- Game State Management ---
	GameState currentState = GameState::ENROLL_PLAYER_1;
	float timeOfLastSwitch = 0.0f;
	float gameTimer = 30.0f; // 30-second game round

	std::vector<PlayerProfile> player_profiles; // Our DB of enrolled players
	std::vector<LivePlayer> live_players; // Faces detected in the current frame

	// --- Cheat/Debug Options ---
	bool cheats_enabled = false;
	FacialExpression p1_cheat_expr = FacialExpression::NEUTRAL;
	FacialExpression p2_cheat_expr = FacialExpression::NEUTRAL;
};
