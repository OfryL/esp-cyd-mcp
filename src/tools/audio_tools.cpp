#include "tools/audio_tools.h"
#include "config.h"

const uint8_t AudioTools::buzzerPin = BUZZER_PIN;
const uint8_t AudioTools::buzzerChannel = BUZZER_CHANNEL;
bool AudioTools::buzzerEnabled = true;
bool AudioTools::melodyPlaying = false;
Melody AudioTools::currentMelody;
size_t AudioTools::currentNoteIndex = 0;
unsigned long AudioTools::noteStartTime = 0;
uint8_t AudioTools::volume = 50;
std::map<String, Melody> AudioTools::predefinedMelodies;

void AudioTools::init() {
    pinMode(buzzerPin, OUTPUT);
    ledcSetup(buzzerChannel, 2000, 8);
    ledcAttachPin(buzzerPin, buzzerChannel);
    
    initPredefinedMelodies();
}

void AudioTools::registerTools() {
    // Play tone tool
    JsonDocument toneParams;
    toneParams["frequency"]["type"] = "integer";
    toneParams["frequency"]["required"] = true;
    toneParams["frequency"]["minimum"] = 20;
    toneParams["frequency"]["maximum"] = 20000;
    toneParams["duration"]["type"] = "integer";
    toneParams["duration"]["default"] = 0;
    toneParams["duration"]["description"] = "Duration in ms (0 = continuous)";
    mcpServer.registerTool("audio.tone", "Play a tone at specified frequency", toneParams, playTone);
    
    // Stop tone tool
    JsonDocument stopParams;
    mcpServer.registerTool("audio.stopTone", "Stop playing tone", stopParams, stopTone);
    
    // Play melody tool
    JsonDocument melodyParams;
    melodyParams["melody"]["type"] = "string";
    melodyParams["melody"]["required"] = true;
    melodyParams["melody"]["description"] = "Melody name or RTTTL string";
    melodyParams["repeat"]["type"] = "boolean";
    melodyParams["repeat"]["default"] = false;
    mcpServer.registerTool("audio.playMelody", "Play a melody", melodyParams, playMelody);
    
    // Stop melody tool
    JsonDocument stopMelodyParams;
    mcpServer.registerTool("audio.stopMelody", "Stop playing melody", stopMelodyParams, stopMelody);
    
    // Play beep tool
    JsonDocument beepParams;
    beepParams["count"]["type"] = "integer";
    beepParams["count"]["default"] = 1;
    beepParams["frequency"]["type"] = "integer";
    beepParams["frequency"]["default"] = 1000;
    beepParams["duration"]["type"] = "integer";
    beepParams["duration"]["default"] = 100;
    beepParams["pause"]["type"] = "integer";
    beepParams["pause"]["default"] = 100;
    mcpServer.registerTool("audio.beep", "Play beep sound", beepParams, playBeep);
    
    // Play pattern tool
    JsonDocument patternParams;
    patternParams["pattern"]["type"] = "array";
    patternParams["pattern"]["required"] = true;
    patternParams["pattern"]["description"] = "Array of {frequency, duration, pause} objects";
    mcpServer.registerTool("audio.playPattern", "Play a pattern of tones", patternParams, playPattern);
    
    // Set volume tool
    JsonDocument volumeParams;
    volumeParams["level"]["type"] = "integer";
    volumeParams["level"]["required"] = true;
    volumeParams["level"]["minimum"] = 0;
    volumeParams["level"]["maximum"] = 100;
    mcpServer.registerTool("audio.setVolume", "Set audio volume (0-100)", volumeParams, setVolume);
    
    // Get volume tool
    JsonDocument getVolumeParams;
    mcpServer.registerTool("audio.getVolume", "Get current audio volume", getVolumeParams, getVolume);
    
    // List melodies tool
    JsonDocument listParams;
    mcpServer.registerTool("audio.listMelodies", "List available melodies", listParams, listMelodies);
    
    // Save melody tool
    JsonDocument saveParams;
    saveParams["name"]["type"] = "string";
    saveParams["name"]["required"] = true;
    saveParams["rtttl"]["type"] = "string";
    saveParams["rtttl"]["required"] = true;
    saveParams["rtttl"]["description"] = "RTTTL format melody string";
    mcpServer.registerTool("audio.saveMelody", "Save a custom melody", saveParams, saveMelody);
    
    // Delete melody tool
    JsonDocument deleteParams;
    deleteParams["name"]["type"] = "string";
    deleteParams["name"]["required"] = true;
    mcpServer.registerTool("audio.deleteMelody", "Delete a custom melody", deleteParams, deleteMelody);
    
    // Play notification tool
    JsonDocument notifParams;
    notifParams["type"]["type"] = "string";
    notifParams["type"]["enum"] = JsonArray();
    notifParams["type"]["enum"].add("success");
    notifParams["type"]["enum"].add("error");
    notifParams["type"]["enum"].add("warning");
    notifParams["type"]["enum"].add("info");
    notifParams["type"]["default"] = "info";
    mcpServer.registerTool("audio.notification", "Play notification sound", notifParams, playNotification);
    
    // Play alarm tool
    JsonDocument alarmParams;
    alarmParams["duration"]["type"] = "integer";
    alarmParams["duration"]["default"] = 5000;
    alarmParams["type"]["type"] = "string";
    alarmParams["type"]["enum"] = JsonArray();
    alarmParams["type"]["enum"].add("fire");
    alarmParams["type"]["enum"].add("burglar");
    alarmParams["type"]["enum"].add("medical");
    alarmParams["type"]["default"] = "fire";
    mcpServer.registerTool("audio.alarm", "Play alarm sound", alarmParams, playAlarm);
    
    // Enable/disable buzzer tool
    JsonDocument enableParams;
    enableParams["enabled"]["type"] = "boolean";
    enableParams["enabled"]["required"] = true;
    mcpServer.registerTool("audio.enable", "Enable or disable buzzer", enableParams, enableBuzzer);
}

void AudioTools::loop() {
    if (melodyPlaying) {
        processMelody();
    }
}

JsonDocument AudioTools::playTone(const JsonDocument& params) {
    if (!buzzerEnabled) {
        JsonDocument result;
        result["success"] = false;
        result["error"] = "Buzzer is disabled";
        return result;
    }
    
    uint16_t frequency = params["frequency"];
    uint32_t duration = params["duration"] | 0;
    
    ledcWriteTone(buzzerChannel, frequency);
    ledcWrite(buzzerChannel, volume * 255 / 100);
    
    if (duration > 0) {
        delay(duration);
        ledcWrite(buzzerChannel, 0);
    }
    
    JsonDocument result;
    result["success"] = true;
    result["frequency"] = frequency;
    result["duration"] = duration;
    
    return result;
}

JsonDocument AudioTools::stopTone(const JsonDocument& params) {
    ledcWrite(buzzerChannel, 0);
    
    JsonDocument result;
    result["success"] = true;
    result["stopped"] = true;
    
    return result;
}

JsonDocument AudioTools::playMelody(const JsonDocument& params) {
    if (!buzzerEnabled) {
        JsonDocument result;
        result["success"] = false;
        result["error"] = "Buzzer is disabled";
        return result;
    }
    
    String melodyName = params["melody"];
    bool repeat = params["repeat"] | false;
    
    // Check if it's a predefined melody
    auto it = predefinedMelodies.find(melodyName);
    if (it != predefinedMelodies.end()) {
        currentMelody = it->second;
        currentMelody.repeat = repeat;
    } else {
        // Try to parse as RTTTL
        currentMelody = parseRTTTL(melodyName);
        currentMelody.repeat = repeat;
    }
    
    melodyPlaying = true;
    currentNoteIndex = 0;
    noteStartTime = millis();
    
    JsonDocument result;
    result["success"] = true;
    result["melody"] = currentMelody.name;
    result["notes"] = currentMelody.notes.size();
    result["repeat"] = repeat;
    
    return result;
}

JsonDocument AudioTools::stopMelody(const JsonDocument& params) {
    melodyPlaying = false;
    ledcWrite(buzzerChannel, 0);
    
    JsonDocument result;
    result["success"] = true;
    result["stopped"] = true;
    
    return result;
}

JsonDocument AudioTools::playBeep(const JsonDocument& params) {
    if (!buzzerEnabled) {
        JsonDocument result;
        result["success"] = false;
        result["error"] = "Buzzer is disabled";
        return result;
    }
    
    int count = params["count"] | 1;
    uint16_t frequency = params["frequency"] | 1000;
    uint16_t duration = params["duration"] | 100;
    uint16_t pause = params["pause"] | 100;
    
    for (int i = 0; i < count; i++) {
        playNote(frequency, duration);
        if (i < count - 1) {
            delay(pause);
        }
    }
    
    JsonDocument result;
    result["success"] = true;
    result["count"] = count;
    result["frequency"] = frequency;
    result["duration"] = duration;
    
    return result;
}

JsonDocument AudioTools::playPattern(const JsonDocument& params) {
    if (!buzzerEnabled) {
        JsonDocument result;
        result["success"] = false;
        result["error"] = "Buzzer is disabled";
        return result;
    }
    
    JsonArray pattern = params["pattern"].as<JsonArray>();
    
    for (JsonObject note : pattern) {
        uint16_t frequency = note["frequency"] | 1000;
        uint16_t duration = note["duration"] | 100;
        uint16_t pause = note["pause"] | 50;
        
        playNote(frequency, duration);
        delay(pause);
    }
    
    JsonDocument result;
    result["success"] = true;
    result["notes"] = pattern.size();
    
    return result;
}

JsonDocument AudioTools::setVolume(const JsonDocument& params) {
    volume = constrain(params["level"], 0, 100);
    
    JsonDocument result;
    result["success"] = true;
    result["volume"] = volume;
    
    return result;
}

JsonDocument AudioTools::getVolume(const JsonDocument& params) {
    JsonDocument result;
    result["volume"] = volume;
    result["enabled"] = buzzerEnabled;
    
    return result;
}

JsonDocument AudioTools::listMelodies(const JsonDocument& params) {
    JsonDocument result;
    JsonArray melodies = result.createNestedArray("melodies");
    
    for (const auto& pair : predefinedMelodies) {
        JsonObject melody = melodies.createNestedObject();
        melody["name"] = pair.first;
        melody["notes"] = pair.second.notes.size();
        melody["tempo"] = pair.second.tempo;
    }
    
    result["count"] = melodies.size();
    
    return result;
}

JsonDocument AudioTools::saveMelody(const JsonDocument& params) {
    String name = params["name"];
    String rtttl = params["rtttl"];
    
    Melody melody = parseRTTTL(rtttl);
    melody.name = name;
    
    predefinedMelodies[name] = melody;
    
    JsonDocument result;
    result["success"] = true;
    result["name"] = name;
    result["notes"] = melody.notes.size();
    
    return result;
}

JsonDocument AudioTools::deleteMelody(const JsonDocument& params) {
    String name = params["name"];
    
    auto it = predefinedMelodies.find(name);
    if (it == predefinedMelodies.end()) {
        JsonDocument result;
        result["success"] = false;
        result["error"] = "Melody not found";
        return result;
    }
    
    predefinedMelodies.erase(it);
    
    JsonDocument result;
    result["success"] = true;
    result["deleted"] = name;
    
    return result;
}

JsonDocument AudioTools::playNotification(const JsonDocument& params) {
    if (!buzzerEnabled) {
        JsonDocument result;
        result["success"] = false;
        result["error"] = "Buzzer is disabled";
        return result;
    }
    
    String type = params["type"] | "info";
    
    if (type == "success") {
        playNote(NOTE_C5, 100);
        delay(50);
        playNote(NOTE_E5, 100);
        delay(50);
        playNote(NOTE_G5, 200);
    } else if (type == "error") {
        playNote(NOTE_C4, 200);
        delay(100);
        playNote(NOTE_C4, 200);
    } else if (type == "warning") {
        playNote(NOTE_E4, 150);
        delay(75);
        playNote(NOTE_E4, 150);
    } else { // info
        playNote(NOTE_G4, 150);
    }
    
    JsonDocument result;
    result["success"] = true;
    result["type"] = type;
    
    return result;
}

JsonDocument AudioTools::playAlarm(const JsonDocument& params) {
    if (!buzzerEnabled) {
        JsonDocument result;
        result["success"] = false;
        result["error"] = "Buzzer is disabled";
        return result;
    }
    
    uint32_t duration = params["duration"] | 5000;
    String type = params["type"] | "fire";
    
    unsigned long startTime = millis();
    
    while (millis() - startTime < duration) {
        if (type == "fire") {
            // Fire alarm pattern
            for (int i = 0; i < 3; i++) {
                playNote(800, 100);
                delay(100);
            }
            delay(200);
        } else if (type == "burglar") {
            // Burglar alarm pattern
            for (int freq = 400; freq < 1600; freq += 100) {
                ledcWriteTone(buzzerChannel, freq);
                ledcWrite(buzzerChannel, volume * 255 / 100);
                delay(20);
            }
            ledcWrite(buzzerChannel, 0);
            delay(100);
        } else { // medical
            // Medical alarm pattern
            playNote(1000, 500);
            delay(500);
        }
        
        // Check if we should stop
        if (millis() - startTime >= duration) break;
    }
    
    ledcWrite(buzzerChannel, 0);
    
    JsonDocument result;
    result["success"] = true;
    result["type"] = type;
    result["duration"] = duration;
    
    return result;
}

JsonDocument AudioTools::enableBuzzer(const JsonDocument& params) {
    buzzerEnabled = params["enabled"];
    
    if (!buzzerEnabled) {
        // Stop any playing sound
        melodyPlaying = false;
        ledcWrite(buzzerChannel, 0);
    }
    
    JsonDocument result;
    result["success"] = true;
    result["enabled"] = buzzerEnabled;
    
    return result;
}

void AudioTools::initPredefinedMelodies() {
    // Mario theme
    Melody mario;
    mario.name = "Mario";
    mario.tempo = 120;
    mario.notes = {
        {NOTE_E5, 80, 10}, {NOTE_E5, 80, 10}, {0, 80, 10}, {NOTE_E5, 80, 10},
        {0, 80, 10}, {NOTE_C5, 80, 10}, {NOTE_E5, 160, 10}, {NOTE_G5, 160, 10},
        {0, 160, 10}, {NOTE_G4, 160, 10}
    };
    predefinedMelodies["Mario"] = mario;
    
    // Star Wars theme
    Melody starwars;
    starwars.name = "StarWars";
    starwars.tempo = 108;
    starwars.notes = {
        {NOTE_A4, 500, 50}, {NOTE_A4, 500, 50}, {NOTE_A4, 500, 50},
        {NOTE_F4, 350, 50}, {NOTE_C5, 150, 50}, {NOTE_A4, 500, 50},
        {NOTE_F4, 350, 50}, {NOTE_C5, 150, 50}, {NOTE_A4, 650, 50}
    };
    predefinedMelodies["StarWars"] = starwars;
    
    // Happy Birthday
    Melody birthday;
    birthday.name = "HappyBirthday";
    birthday.tempo = 140;
    birthday.notes = {
        {NOTE_C4, 200, 25}, {NOTE_C4, 100, 25}, {NOTE_D4, 400, 25},
        {NOTE_C4, 400, 25}, {NOTE_F4, 400, 25}, {NOTE_E4, 800, 25},
        {NOTE_C4, 200, 25}, {NOTE_C4, 100, 25}, {NOTE_D4, 400, 25},
        {NOTE_C4, 400, 25}, {NOTE_G4, 400, 25}, {NOTE_F4, 800, 25}
    };
    predefinedMelodies["HappyBirthday"] = birthday;
}

void AudioTools::playNote(uint16_t frequency, uint16_t duration) {
    if (frequency > 0) {
        ledcWriteTone(buzzerChannel, frequency);
        ledcWrite(buzzerChannel, volume * 255 / 100);
    } else {
        ledcWrite(buzzerChannel, 0);
    }
    
    delay(duration);
    ledcWrite(buzzerChannel, 0);
}

void AudioTools::processMelody() {
    if (currentNoteIndex >= currentMelody.notes.size()) {
        if (currentMelody.repeat) {
            currentNoteIndex = 0;
        } else {
            melodyPlaying = false;
            ledcWrite(buzzerChannel, 0);
            return;
        }
    }
    
    unsigned long currentTime = millis();
    Note& currentNote = currentMelody.notes[currentNoteIndex];
    
    if (currentTime - noteStartTime >= currentNote.duration + currentNote.pause) {
        currentNoteIndex++;
        noteStartTime = currentTime;
        
        if (currentNoteIndex < currentMelody.notes.size()) {
            Note& nextNote = currentMelody.notes[currentNoteIndex];
            if (nextNote.frequency > 0) {
                ledcWriteTone(buzzerChannel, nextNote.frequency);
                ledcWrite(buzzerChannel, volume * 255 / 100);
            } else {
                ledcWrite(buzzerChannel, 0);
            }
        }
    } else if (currentTime - noteStartTime >= currentNote.duration) {
        // Note finished, in pause period
        ledcWrite(buzzerChannel, 0);
    }
}

uint16_t AudioTools::noteToFrequency(const String& note) {
    // Simple note to frequency conversion
    // Format: C4, D#5, etc.
    if (note.length() < 2) return 0;
    
    char noteName = note.charAt(0);
    bool sharp = note.charAt(1) == '#';
    int octave = note.charAt(sharp ? 2 : 1) - '0';
    
    int noteIndex = 0;
    switch (noteName) {
        case 'C': noteIndex = 0; break;
        case 'D': noteIndex = 2; break;
        case 'E': noteIndex = 4; break;
        case 'F': noteIndex = 5; break;
        case 'G': noteIndex = 7; break;
        case 'A': noteIndex = 9; break;
        case 'B': noteIndex = 11; break;
        default: return 0;
    }
    
    if (sharp) noteIndex++;
    
    // Calculate frequency (A4 = 440Hz)
    int halfSteps = (octave - 4) * 12 + noteIndex - 9;
    return 440 * pow(2, halfSteps / 12.0);
}

Melody AudioTools::parseRTTTL(const String& rtttl) {
    // Simple RTTTL parser
    Melody melody;
    melody.tempo = 120;
    melody.repeat = false;
    
    // Extract name
    int colonIndex = rtttl.indexOf(':');
    if (colonIndex > 0) {
        melody.name = rtttl.substring(0, colonIndex);
    }
    
    // For now, return a simple melody
    // Full RTTTL parsing would be more complex
    melody.notes = {
        {NOTE_C4, 250, 50},
        {NOTE_E4, 250, 50},
        {NOTE_G4, 250, 50},
        {NOTE_C5, 500, 50}
    };
    
    return melody;
}