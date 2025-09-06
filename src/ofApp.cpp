#include "ofApp.h"

// --- Constants for Expression Classification ---
const float MOUTH_ASPECT_RATIO_SMILE_THRESHOLD = 0.4;
const float EYE_ASPECT_RATIO_SURPRISE_THRESHOLD = 0.35;
const float EYE_ASPECT_RATIO_WINK_THRESHOLD = 0.15;
const float RECOGNITION_THRESHOLD = 0.6; // dlib's recommended threshold for face matching

//--------------------------------------------------------------
void ofApp::setup() {
	ofSetWindowTitle("MugShot - Expression Hero");
	ofSetFrameRate(30);
	ofSetBackgroundColor(20);

	initializeCamera();

	// --- Load dlib Models ---
	try {
		face_detector = dlib::get_frontal_face_detector();
		dlib::deserialize(ofToDataPath("shape_predictor_68_face_landmarks.dat")) >> landmark_predictor;
		dlib::deserialize(ofToDataPath("dlib_face_recognition_resnet_model_v1.dat")) >> face_recognizer;
		ofLogNotice("ofApp") << "dlib models loaded successfully.";
	} catch (const std::exception & e) {
		ofLogError("ofApp") << "Error loading dlib models: " << e.what();
		ofExit(); // Critical error, cannot continue
	}
}

//--------------------------------------------------------------
void ofApp::update() {
	cam.update();
	if (!cam.isFrameNew() && currentState == GameState::GAMEPLAY) return;

	// State machine for the game
	switch (currentState) {
	case GameState::ENROLL_PLAYER_1:
	case GameState::ENROLL_PLAYER_2:
		// No logic needed here, input is handled in keyPressed
		break;

	case GameState::GAMEPLAY: {
		live_players.clear();
		dlib::matrix<dlib::rgb_pixel> dlib_img;
		ofxdlib::toDlib(cam.getPixels(), dlib_img);

		auto detected_faces = face_detector(dlib_img);

		for (const auto & face_rect : detected_faces) {
			auto shape = landmark_predictor(dlib_img, face_rect);
			dlib::matrix<float, 0, 1> live_descriptor = face_recognizer.compute_face_descriptor(dlib_img, shape);

			float min_dist = 1.0;
			int best_match_id = -1;
			for (const auto & profile : player_profiles) {
				float dist = dlib::length(live_descriptor - profile.descriptor);
				if (dist < min_dist) {
					min_dist = dist;
					best_match_id = profile.id;
				}
			}

			LivePlayer live_p;
			live_p.box = ofxdlib::toOf(face_rect);
			live_p.currentExpression = classifyExpression(shape);

			if (best_match_id != -1 && min_dist < RECOGNITION_THRESHOLD) {
				live_p.id = best_match_id;

				// Apply cheats if enabled
				if (cheats_enabled) {
					if (live_p.id == 1) live_p.currentExpression = p1_cheat_expr;
					if (live_p.id == 2) live_p.currentExpression = p2_cheat_expr;
				}

				// Update score for the correct player profile
				for (auto & profile : player_profiles) {
					if (profile.id == live_p.id && live_p.currentExpression == profile.requiredExpression) {
						profile.score += 10 * ofGetLastFrameTime();
					}
				}
			}
			live_players.push_back(live_p);
		}

		// Update game timer
		gameTimer -= ofGetLastFrameTime();
		if (gameTimer <= 0) {
			currentState = GameState::GAME_OVER;
		}

		// Switch required expressions every 5 seconds
		if (ofGetElapsedTimef() - timeOfLastSwitch > 5.0f) {
			for (auto & profile : player_profiles) {
				int random = ofRandom(3); // 0, 1, or 2
				if (random == 0)
					profile.requiredExpression = FacialExpression::SMILE;
				else if (random == 1)
					profile.requiredExpression = FacialExpression::SURPRISE;
				else
					profile.requiredExpression = FacialExpression::WINK;
			}
			timeOfLastSwitch = ofGetElapsedTimef();
		}
		break;
	}
	case GameState::GAME_OVER:
		// Game is over, no update logic needed
		break;
	}
}

//--------------------------------------------------------------
void ofApp::draw() {
	ofSetColor(255);
	cam.draw(0, 0);

	// --- Draw UI based on Game State ---
	if (currentState == GameState::ENROLL_PLAYER_1) {
		ofDrawBitmapStringHighlight("PLAYER 1: Look at the camera and press [SPACE] to take your MugShot!", ofGetWidth() / 2 - 250, 100, ofColor::black, ofColor::cyan);
	} else if (currentState == GameState::ENROLL_PLAYER_2) {
		ofDrawBitmapStringHighlight("PLAYER 2: Your turn! Press [SPACE] to take your MugShot!", ofGetWidth() / 2 - 250, 100, ofColor::black, ofColor::magenta);
		ofSetColor(255);
		p1_photo.draw(10, 10, 160, 120);
		ofDrawBitmapStringHighlight("P1 Locked In", 10, 140);
	} else if (currentState == GameState::GAMEPLAY || currentState == GameState::GAME_OVER) {
		// Draw live player boxes and info
		for (const auto & live_p : live_players) {
			ofColor c = ofColor::yellow;
			std::string label = "Unknown";
			if (live_p.id != -1) {
				for (const auto & profile : player_profiles) {
					if (profile.id == live_p.id) {
						c = profile.color;
						label = "P" + ofToString(profile.id);
						break;
					}
				}
			}
			ofNoFill();
			ofSetColor(c);
			ofSetLineWidth(3);
			ofDrawRectangle(live_p.box);
			ofDrawBitmapStringHighlight(label, live_p.box.getTopLeft() + ofPoint(5, 20), ofColor::black, c);
		}

		// Draw main game UI
		int y_offset = 40;
		for (const auto & profile : player_profiles) {
			std::string required_expr_str;
			switch (profile.requiredExpression) {
			case FacialExpression::SMILE:
				required_expr_str = "SMILE! :)";
				break;
			case FacialExpression::SURPRISE:
				required_expr_str = "SURPRISE! :O";
				break;
			case FacialExpression::WINK:
				required_expr_str = "WINK! ;)";
				break;
			default:
				break;
			}
			std::string player_info = "P" + ofToString(profile.id) + " Score: " + ofToString(static_cast<int>(profile.score)) + " | DO: " + required_expr_str;
			ofDrawBitmapStringHighlight(player_info, 20, y_offset, ofColor::black, profile.color);
			y_offset += 30;
		}
		ofDrawBitmapStringHighlight("Time: " + ofToString(static_cast<int>(gameTimer)), ofGetWidth() - 150, 40);
	}

	if (currentState == GameState::GAME_OVER) {
		ofSetColor(0, 180);
		ofDrawRectangle(0, 0, ofGetWidth(), ofGetHeight());
		std::string winner_text;
		if (player_profiles.size() == 2) {
			if (player_profiles[0].score > player_profiles[1].score)
				winner_text = "PLAYER 1 WINS!";
			else if (player_profiles[1].score > player_profiles[0].score)
				winner_text = "PLAYER 2 WINS!";
			else
				winner_text = "IT'S A TIE!";
		}
		ofDrawBitmapStringHighlight("GAME OVER", ofGetWidth() / 2 - 50, ofGetHeight() / 2 - 20);
		ofDrawBitmapStringHighlight(winner_text, ofGetWidth() / 2 - 80, ofGetHeight() / 2 + 20);
		ofDrawBitmapStringHighlight("Press [R] to play again", ofGetWidth() / 2 - 100, ofGetHeight() / 2 + 60);
	}

	if (cheats_enabled) {
		ofDrawBitmapStringHighlight("CHEATS ENABLED", 20, ofGetHeight() - 20, ofColor::red, ofColor::white);
	}
}

//--------------------------------------------------------------
void ofApp::keyPressed(int key) {
	if (key == ' ') { // Spacebar to capture photo
		if (currentState == GameState::ENROLL_PLAYER_1) {
			p1_photo.setFromPixels(cam.getPixels());
			if (processEnrollmentPhoto(p1_photo, 1)) {
				currentState = GameState::ENROLL_PLAYER_2;
			}
		} else if (currentState == GameState::ENROLL_PLAYER_2) {
			p2_photo.setFromPixels(cam.getPixels());
			if (processEnrollmentPhoto(p2_photo, 2)) {
				timeOfLastSwitch = ofGetElapsedTimef();
				currentState = GameState::GAMEPLAY;
			}
		}
	}

	if (key == 'r' || key == 'R') {
		resetGame();
	}

	if (key == 'c' || key == 'C') {
		cheats_enabled = !cheats_enabled;
	}

	// --- Cheat Keybinds ---
	if (cheats_enabled) {
		// Player 1 Cheats (Q, W, E)
		if (key == 'q') p1_cheat_expr = FacialExpression::NEUTRAL;
		if (key == 'w') p1_cheat_expr = FacialExpression::SMILE;
		if (key == 'e') p1_cheat_expr = FacialExpression::SURPRISE;
		// Player 2 Cheats (A, S, D)
		if (key == 'a') p2_cheat_expr = FacialExpression::NEUTRAL;
		if (key == 's') p2_cheat_expr = FacialExpression::SMILE;
		if (key == 'd') p2_cheat_expr = FacialExpression::SURPRISE;
	}
}

//--------------------------------------------------------------
bool ofApp::processEnrollmentPhoto(const ofImage & photo, int playerID) {
	dlib::matrix<dlib::rgb_pixel> dlib_img;
	ofxdlib::toDlib(photo, dlib_img);
	auto faces = face_detector(dlib_img);
	if (faces.size() != 1) {
		ofLogWarning("Enrollment") << "Failed for P" << playerID << ". Found " << faces.size() << " faces. Please try again.";
		return false;
	}
	auto shape = landmark_predictor(dlib_img, faces[0]);
	dlib::matrix<float, 0, 1> descriptor = face_recognizer.compute_face_descriptor(dlib_img, shape);
	player_profiles.push_back({ playerID, (playerID == 1) ? ofColor::cyan : ofColor::magenta, descriptor });
	ofLogNotice("Enrollment") << "Successfully enrolled Player " << playerID;
	return true;
}

//--------------------------------------------------------------
FacialExpression ofApp::classifyExpression(const dlib::full_object_detection & landmarks) {
	if (landmarks.num_parts() != 68) return FacialExpression::UNKNOWN;

	auto get_ear = [&](int start_index) {
		float a = dlib::length(landmarks.part(start_index + 1) - landmarks.part(start_index + 5));
		float b = dlib::length(landmarks.part(start_index + 2) - landmarks.part(start_index + 4));
		float c = dlib::length(landmarks.part(start_index) - landmarks.part(start_index + 3));
		if (c < 1.0f) return 0.0f;
		return (a + b) / (2.0f * c);
	};

	float left_ear = get_ear(36);
	float right_ear = get_ear(42);
	float avg_ear = (left_ear + right_ear) / 2.0f;

	if (avg_ear > EYE_ASPECT_RATIO_SURPRISE_THRESHOLD) {
		return FacialExpression::SURPRISE;
	}

	if ((left_ear < EYE_ASPECT_RATIO_WINK_THRESHOLD && right_ear > EYE_ASPECT_RATIO_WINK_THRESHOLD * 1.5) || (right_ear < EYE_ASPECT_RATIO_WINK_THRESHOLD && left_ear > EYE_ASPECT_RATIO_WINK_THRESHOLD * 1.5)) {
		return FacialExpression::WINK;
	}

	float mouth_width = dlib::length(landmarks.part(48) - landmarks.part(54));
	float mouth_height = dlib::length(landmarks.part(51) - landmarks.part(57));
	if (mouth_width < 1.0f) return FacialExpression::NEUTRAL;
	float mouth_aspect_ratio = mouth_height / mouth_width;

	if (mouth_aspect_ratio > MOUTH_ASPECT_RATIO_SMILE_THRESHOLD) {
		return FacialExpression::SMILE;
	}

	return FacialExpression::NEUTRAL;
}

//--------------------------------------------------------------
void ofApp::initializeCamera() {
	cam.setDeviceID(0);
	cam.setDesiredFrameRate(30);
	cam.initGrabber(1280, 720); // Higher resolution for better detection
}

//--------------------------------------------------------------
void ofApp::resetGame() {
	player_profiles.clear();
	live_players.clear();
	gameTimer = 30.0f;
	currentState = GameState::ENROLL_PLAYER_1;
	ofLogNotice("ofApp") << "Game has been reset.";
}
