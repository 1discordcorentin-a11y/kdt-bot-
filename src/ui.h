#pragma once
void SetupUI();
void DrawUI();
void SetScene(int index);
int SceneCount();
const char* SceneName(int index);
void PrepareInteractionTest(int frame);
bool CheckInteractionTest(int frame);

int InteractionCheckCount();
int InteractionFrameCount();

void SetCaptureMode(bool capture);
void RequestHostClose();
void RequestHostMinimize();
