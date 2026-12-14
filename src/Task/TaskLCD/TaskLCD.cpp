#include "TaskLCD.h"

void TaskLCD::tick()
{
    int indexes[2][6] = {};
    int elem1 = 0, elem2 = 0;
    String messages[2][3] = {};

    // Current values
    HandshakeState handshake = State::getHandshake();
    WorkState work = State::matchWorkState(WorkState::AUTOMATIC)
        ? WorkState::AUTOMATIC
        : WorkState::MANUAL;
    ProblemState problem = State::getSystemState();

    int measure = servoMotor->getAngle();
    int objective = State::getPercentage();
    float level = State::getWaterLevel();

    // Detect changes
    bool handshakeChanged = handshake != this->lastHanshake;
    bool workChanged = work != this->lastWork;
    bool problemChanged = problem != this->lastProblem;
    bool measureChanged = measure != this->lastMeasure;
    bool objectiveChanged = objective != this->lastObjective;
    bool levelChanged = level != this->lastLevel;

    // Add a segment using inclusive start/end columns.
    auto addSegment = [&](int row, int start, int end, const String& message) {
        int slot = (row == 0) ? elem1++ : elem2++;

        if (slot >= 3) {
            if (row == 0) elem1--;
            else elem2--;
            return;
        }

        indexes[row][slot * 2] = start;
        indexes[row][slot * 2 + 1] = end;
        messages[row][slot] = message;
    };

    // Fit a value to the segment width, right-aligned.
    auto fitRight = [](String value, int width) -> String {
        if (value.length() > width) {
            String overflow = "";
            for (int i = 0; i < width; i++) {
                overflow += '#';
            }
            return overflow;
        }

        while (value.length() < width) {
            value = " " + value;
        }

        return value;
    };

    // =========================================================
    // ROW 1: WORK MODE, SYSTEM STATUS, WATER LEVEL
    // =========================================================

    // Work mode: columns 0-3 normally, 0-6 during STATE/ALL.
    bool wideMode =
        handshake == HandshakeState::STATE ||
        handshake == HandshakeState::ALL ||
        this->lastHanshake == HandshakeState::STATE ||
        this->lastHanshake == HandshakeState::ALL;

    if (workChanged || handshakeChanged) {
        String mode = (work == WorkState::AUTOMATIC) ? "AUTO" : "MANU";

        if (handshake == HandshakeState::STATE ||
            handshake == HandshakeState::ALL) {
            addSegment(0, 0, 6, "H->" + mode);
        } else if (wideMode) {
            // Clear a previous H-> prefix.
            addSegment(0, 0, 6, mode);
        } else {
            addSegment(0, 0, 3, mode);
        }
    }

    // System status.
    if (problemChanged) {
        if (problem == ProblemState::UNCONNECTED) {
            addSegment(0, 8, 15, "UNCONNEC");
        } else if (problem == ProblemState::UNCON_NOTAVAIL) {
            addSegment(0, 8, 15, "UNC NO A");
        } else {
            String status =
                (problem == ProblemState::OK) ? "WL" : "NoA";

            addSegment(0, 8, 11, status);
        }
    }

    // Water level: columns 12-15.
    bool levelAvailable =
        problem != ProblemState::UNCONNECTED &&
        problem != ProblemState::UNCON_NOTAVAIL;

    if (levelAvailable && (levelChanged || problemChanged)) {
        addSegment(0, 12, 15, fitRight(String(level, 1), 4));
    }

    // =========================================================
    // ROW 2: CURRENT POSITION, HANDSHAKE / OBJ, TARGET
    // =========================================================

    // Current position: columns 4-6.
    if (measureChanged) {
        addSegment(1, 4, 6, fitRight(String(measure), 3));
    }

    // Label: OBJ normally, H-> during VALVE/ALL.
    if (handshakeChanged) {
        if (handshake == HandshakeState::VALVE ||
            handshake == HandshakeState::ALL) {
            addSegment(1, 9, 11, "H->");
        } else {
            addSegment(1, 9, 11, "OBJ");
        }
    }

    // Target opening: columns 12-14.
    if (objectiveChanged) {
        addSegment(1, 12, 14, fitRight(String(objective), 3));
    }

    // Write only the segments that need updating.
    if (elem1 > 0 || elem2 > 0) {
        lcdDisplay->printIn(indexes, messages, elem1, elem2);
    }

    // Update cached values.
    this->lastHanshake = handshake;
    this->lastProblem = problem;
    this->lastWork = work;
    this->lastLevel = level;
    this->lastMeasure = measure;
    this->lastObjective = objective;
}