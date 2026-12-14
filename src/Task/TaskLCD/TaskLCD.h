#ifndef __TASKLCD__
#define __TASKLCD__

#include "Task/Task.h"

class TaskLCD: public Task{
    private:
        HandshakeState lastHanshake = HandshakeState::IDLE;
        ProblemState lastProblem = ProblemState::OK;
        WorkState lastWork = WorkState::AUTOMATIC;
        float lastLevel = State::getWaterLevel();
        int lastMeasure = servoMotor->getAngle();
        int lastObjective = State::getPercentage();
    public:
        void tick() override;
        inline TaskType getType() override{
            return TaskType::T_LCD;
        }
};
#endif