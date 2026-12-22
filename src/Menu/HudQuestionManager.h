#line 1 "Menu/HudQuestionManager.h"
 
 
#ifndef MENU_HUDQUESTIONMANAGER_H
#define MENU_HUDQUESTIONMANAGER_H
#include "../Core/BuildConfig.h"
#if !DEDICATED
#include <vector>
namespace dice { namespace hfe { namespace hud {
 
 
 
struct HudQuestion {
    int category;
    int id;
    double createdAt;
    double remainingTime;
    unsigned char unknown18[8];  
};
class HudQuestionManager {
public:
    HudQuestionManager();
    ~HudQuestionManager();  
    void setDuration(int category, double duration);
    int getCount(int category);
    HudQuestion* selectQuestion();
    void removeQuestion(HudQuestion* question, bool redisplay);
    void clearCategory(int category);
    void clear();
    void update(float elapsed);  
     
     
     
    void removeQuestions(int category, int id, bool redisplay, float delay);
    void addQuestion(int category, int id, bool redisplay);
    void reply(bool affirmative);  
    void replyAll(bool affirmative);  
    void replyCategory(int category, bool affirmative, bool silent, bool redisplay);

    void displayQuestion(HudQuestion* question);
    void expireQuestion(HudQuestion* question);
    void replyQuestion(HudQuestion*, bool affirmative, bool silent, bool redisplay);
private:
    friend struct HudQuestionFixture;
    void removeMatchingQuestions(int category, int id);
    std::vector<HudQuestion*> m_questions[7];  
    double m_durations[7];  
    double m_displayDelay;  
};
} } }
#endif
#endif
