// written by bastiaan konings schuiling 2008 - 2015
// this work is public domain. the code is undocumented, scruffy, untested, and should generally not be used for anything important.
// i do not offer support, so don't ask. to be used for inspiration :)

#include "pc/ponte.hpp"
#include "match.hpp"

#include "../carreira/carreira.hpp"
#include "../carreira/teste.hpp"

#include "../training/training_manager.hpp"

#include "base/gamecontext.hpp"
#include "base/profiler.hpp"

bool Match::IsTrainingMode() const {
  return trainingManager != nullptr;
}

#include "gametask.hpp"
#include "menu/menutask.hpp"
#include "systems/graphics/graphics_system.hpp"
#include "hid/ihidevice.hpp"
#include "hid/gamepad.hpp"
#include "framework/scheduler.hpp"
#include "base/geometry/trianglemeshutils.hpp"
#include "blunted.hpp"
#include "onthepitch/match.hpp"
#include "proceduralpitch.hpp"

#include "scene/objectfactory.hpp"
#include "utils/splitgeometry.hpp"
#include "utils/directoryparser.hpp"
#include "AIsupport/AIfunctions.hpp"
#include "scene/objects/light.hpp"

#include "managers/resourcemanagerpool.hpp"
#include "scene/resources/soundbuffer.hpp"

#include "base/geometry/triangle.hpp"

#include "player/playerofficial.hpp"

#include "base/log.hpp"

#ifndef GPFB_HEADLESS
#include "menu/pagefactory.hpp"
#include "carreira/torcida.hpp"
#include "systems/graphics/rendering/interface_renderer3d.hpp"
#include "menu/startmatch/loadingmatch.hpp"
#endif

#ifdef __ANDROID__
#include <jni.h>
#include <SDL.h>
#include "managers/usereventmanager.hpp"
#endif

const unsigned int replaySize_ms = 10000;
const unsigned int camPosSize = 150;//180; //130

Match::Match(MatchData *matchData, GameContext *context) : matchData(matchData), context(context), controllers(context->controllers) {

  Log(e_Notice, "Match", "Match", "Starting Match");

  _positionLogging = false;

  // shared ptr to menutask, because menutask shouldn't die before match does
#ifndef GPFB_HEADLESS
  menuTask = context->menuTask;
#endif

  trainingManager = nullptr;
  camNova = true;
  camera2DForward = Vector3(0.0f, 1.0f, 0.0f);
  iterations.SetData(0);
  actualTime_ms = 0;
  buf_matchTime_ms = 0;
  buf_actualTime_ms = 0;
  goalScoredTimer = 0;

#ifndef GPFB_HEADLESS
  perfCaption = 0;
  lastPerfUpdateTime_ms = 0;
  replayState->dirty = false;
#endif

  resetNetting = false;
  nettingHasChanged = false;

  // A tela de opcoes do Android manda a duracao (0 = 5 min, 1 = 25 min) e a dificuldade (0 a 1)
  matchDurationFactor = context->config->GetReal("match_duration", 1.0) * 0.2f + 0.05f;
  if (const char *d = std::getenv("MATCH_DURATION")) matchDurationFactor = (5.0f + clamp((float)atof(d), 0.0f, 1.0f) * 20.0f) / 90.0f;
  if (Carreira::Get().Ligada()) matchDurationFactor = Carreira::Get().Minutos() / 90.0f;
  matchDifficulty = context->config->GetReal("match_difficulty", 0.8f);
  if (const char *d = std::getenv("MATCH_DIFFICULTY")) matchDifficulty = clamp((float)atof(d), 0.0f, 1.0f);

  Log(e_Notice, "Match", "Match", "Creating dynamicNode");

  dynamicNode = boost::intrusive_ptr<Node>(new Node("dynamicNode"));
#ifndef GPFB_HEADLESS
  context->scene3D->AddNode(dynamicNode);

  Log(e_Notice, "Match", "Match", "Adding debugpilons");

  dynamicNode->AddObject(context->greenPilon);
  dynamicNode->AddObject(context->bluePilon);
  dynamicNode->AddObject(context->yellowPilon);
  dynamicNode->AddObject(context->redPilon);
  dynamicNode->AddObject(context->smallDebugCircle1);
  dynamicNode->AddObject(context->smallDebugCircle2);
  dynamicNode->AddObject(context->largeDebugCircle);
#endif


  // ball

  Log(e_Notice, "Match", "Match", "Creating a ball");

  ball = new Ball(this);


  // animation database

  Log(e_Notice, "Match", "Match", "Loading player animations");

#ifndef GPFB_HEADLESS
  anims = boost::shared_ptr<AnimCollection>(new AnimCollection(context->scene3D));
#else
  anims = boost::shared_ptr<AnimCollection>(new AnimCollection(boost::shared_ptr<blunted::Scene3D>()));
#endif
  anims->Load("media/animations");


  // cache animation positions

  Log(e_Notice, "Match", "Match", "Caching animation positions");

  const std::vector < Animation* > &animationsTmp = anims->GetAnimations();
  for (unsigned int i = 0; i < animationsTmp.size(); i++) {
    std::vector<Vector3> positions;
    Animation *someAnim = animationsTmp.at(i);
    Quaternion dud;
    Vector3 position;
    //printf("name: %s\n", someAnim->GetName().c_str());
    for (int frame = 0; frame < someAnim->GetFrameCount(); frame++) {
      someAnim->GetKeyFrame("player", frame, dud, position, false, true);
      position.coords[2] = 0.0f;
      positions.push_back(position);
      //position.Print();
    }
    //printf("\n");
    animPositionCache.insert(std::pair < Animation*, std::vector<Vector3> >(someAnim, positions));
  }


  // full body model template

  Log(e_Notice, "Match", "Match", "Loading fullbody object");

  ObjectLoader loader;
#ifndef GPFB_HEADLESS
  fullbodyNode = loader.LoadObject(context->scene3D, "media/objects/players/fullbody.object");
#else
  fullbodyNode = loader.LoadObject(boost::shared_ptr<Scene3D>(), "media/objects/players/fullbody.object");
#endif

  Log(e_Notice, "Match", "Match", "Fullbody object: getting vertex colors");

  GetVertexColors(colorCoords);

  designatedPossessionPlayer = 0;


  // teams

  Log(e_Notice, "Match", "Match", "Creating teams/players");

  assert(matchData != 0);

  teams[0] = 0;
  teams[1] = 0;
  teams[0] = new Team(0, this, matchData->GetTeamData(0));
  teams[1] = new Team(1, this, matchData->GetTeamData(1));
  teams[0]->InitPlayers(fullbodyNode, colorCoords);
  teams[1]->InitPlayers(fullbodyNode, colorCoords);

  std::vector<Player*> activePlayers;
  teams[0]->GetActivePlayers(activePlayers);
  designatedPossessionPlayer = activePlayers.at(0);
  ballRetainer = 0;


  // officials

  Log(e_Notice, "Match", "Match", "Creating referee/linesmen models");

  std::string kitFilename = "media/objects/players/textures/referee_kit.png";
  boost::intrusive_ptr < Resource<Surface> > kit = ResourceManagerPool::GetInstance().GetManager<Surface>(e_ResourceType_Surface)->Fetch(kitFilename);
  officials = new Officials(this, fullbodyNode, colorCoords, kit, anims);

  dynamicNode->AddObject(officials->GetYellowCardGeom());
  dynamicNode->AddObject(officials->GetRedCardGeom());


  // camera

  Log(e_Notice, "Match", "Match", "Creating camera objects");

#ifndef GPFB_HEADLESS
  camera = static_pointer_cast<Camera>(ObjectFactory::GetInstance().CreateObject("camera", e_ObjectType_Camera));
  context->scene3D->CreateSystemObjects(camera);
  camera->Init();

  camera->SetFOV(25);
  cameraNode = boost::intrusive_ptr<Node>(new Node("cameraNode"));
  cameraNode->AddObject(camera);
  cameraNode->SetPosition(Vector3(40, 0, 100));
  GetDynamicNode()->AddNode(cameraNode);

  cameraUserZoom = context->config->GetReal("camera_zoom", _default_CameraZoom);
  cameraUserHeight = context->config->GetReal("camera_height", _default_CameraHeight);
  cameraUserFOV = context->config->GetReal("camera_fov", _default_CameraFOV);
  cameraUserAngleFactor = context->config->GetReal("camera_anglefactor", _default_CameraAngleFactor);

  autoUpdateIngameCamera = true;
#endif


  // stadium

  Log(e_Notice, "Match", "Match", "Loading stadium");

#ifndef GPFB_HEADLESS
  boost::intrusive_ptr<Node> tmpStadiumNode;
  boost::intrusive_ptr<Node> cenarioNode(new Node("cenario"));
  const bool cenarioNovo = !context->superDebug && cenario.Carrega(context->scene3D, cenarioNode, teams[0]->GetKitUrl(), teams[1]->GetKitUrl());
  if (!context->superDebug && !cenarioNovo) {
    tmpStadiumNode = loader.LoadObject(context->scene3D, "media/objects/stadiums/test/test.object");
    RandomizeAdboards(tmpStadiumNode);
  }
  if (context->superDebug || cenarioNovo) tmpStadiumNode = loader.LoadObject(context->scene3D, "media/objects/stadiums/test/pitchonly.object");
  if (acabamento.Comeca(cenarioNovo ? Cenario::Escolha() : "classico")) ball->TrocaDesenho(acabamento.Bola(context->scene3D));
  acabamento.Gramado(tmpStadiumNode);
  std::list < boost::intrusive_ptr<Geometry> > stadiumGeoms;

  // split stadium geometry into multiple geometry objects, for more efficient culling
  tmpStadiumNode->GetObjects<Geometry>(e_ObjectType_Geometry, stadiumGeoms);
  assert(stadiumGeoms.size() != 0);

  stadiumNode = boost::intrusive_ptr<Node>(new Node("stadium"));

  std::list < boost::intrusive_ptr<Geometry> >::iterator iter = stadiumGeoms.begin();
  while (iter != stadiumGeoms.end()) {
    boost::intrusive_ptr<Node> tmpNode = SplitGeometry(context->scene3D, *iter, 24);
    tmpNode->SetLocalMode(e_LocalMode_Absolute);
    stadiumNode->AddNode(tmpNode);

    iter++;
  }
  tmpStadiumNode->Exit();
  tmpStadiumNode.reset();

  if (cenarioNovo) { cenarioNode->SetLocalMode(e_LocalMode_Absolute); stadiumNode->AddNode(cenarioNode); }
  stadiumNode->SetLocalMode(e_LocalMode_Absolute);
  context->scene3D->AddNode(stadiumNode);
#endif


  // goal netting

  Log(e_Notice, "Match", "Match", "Preparing goal netting");

#ifndef GPFB_HEADLESS
  goalsNode = acabamento.Ligado() ? acabamento.Traves(context->scene3D) : loader.LoadObject(context->scene3D, "media/objects/stadiums/goals.object");
  goalsNode->SetLocalMode(e_LocalMode_Absolute);
  context->scene3D->AddNode(goalsNode);
  if (!acabamento.Ligado()) PrepareGoalNetting();
#endif


  // pitch

  Log(e_Notice, "Match", "Match", "Generating pitch");

  const char *leve = std::getenv("VDC_LEVE");
  if (leve && leve[0] == '1') {
    GeneratePitch(1024, 512, 512, 256, 1024, 512);
  } else if (IsReleaseVersion()) {
    GeneratePitch(2048, 1024, 1024, 512, 2048, 1024);
  } else {
    GeneratePitch(1024, 512, 1024, 512, 2048, 1024);
  }


  // sun

  Log(e_Notice, "Match", "Match", "Loading sun object");

#ifndef GPFB_HEADLESS
  sunNode = loader.LoadObject(context->scene3D, "media/objects/lighting/generic.object");
  GetDynamicNode()->AddNode(sunNode);
  SetRandomSunParams();
#endif


  // human gamers

  Log(e_Notice, "Match", "Match", "Human gamer controller init");
#ifndef GPFB_HEADLESS
  if (Carreira::Get().Ligada() && !Carreira::Get().Exercicio()) { cinema = Carreira::Get().Cinema(); replaySozinho = cinema && Carreira::Get().Replay() && !std::getenv("VDC_RAPIDO"); if (replaySozinho) bolaVista.set_capacity(700); }
#endif
  CriaMarcas();
#ifndef GPFB_HEADLESS
  treinoCampo.Comeca(context->scene3D, GetDynamicNode());
#endif

#ifndef GPFB_HEADLESS
  UpdateControllerSetup();
#endif


  // 12th man sound

  Log(e_Notice, "Match", "Match", "Loading crowd sounds");

#ifndef GPFB_HEADLESS
  boost::intrusive_ptr < Resource<SoundBuffer> > soundBufferRes = ResourceManagerPool::GetInstance().GetManager<SoundBuffer>(e_ResourceType_SoundBuffer)->Fetch("media/sounds/crowd01.wav", true, true);
  crowd01 = boost::static_pointer_cast<Sound>(ObjectFactory::GetInstance().CreateObject("crowd01sound", e_ObjectType_Sound));
  context->scene3D->CreateSystemObjects(crowd01);
  crowd01->SetSoundBuffer(soundBufferRes);
  crowd01->SetGain(0.0f);
  crowd01->SetLoop(true);
  crowd01->Poke(e_SystemType_Audio);
  context->scene3D->AddObject(crowd01);

  soundBufferRes = ResourceManagerPool::GetInstance().GetManager<SoundBuffer>(e_ResourceType_SoundBuffer)->Fetch("media/sounds/crowd02.wav", true, true);
  crowd02 = boost::static_pointer_cast<Sound>(ObjectFactory::GetInstance().CreateObject("crowd02sound", e_ObjectType_Sound));
  context->scene3D->CreateSystemObjects(crowd02);
  crowd02->SetSoundBuffer(soundBufferRes);
  crowd02->SetGain(0.0f);
  crowd02->SetLoop(true);
  crowd02->Poke(e_SystemType_Audio);
  context->scene3D->AddObject(crowd02);

  torcida.reset(new Torcida());
  torcida->Carrega(context->scene3D);
#endif


  // match params

  matchTime_ms = 0;
  pause = false;
  inPlay = false;
  inSetPiece = false;
  goalScored = false;
  ballIsInGoal = false;
  lastGoalTeamID = 0;
  for (unsigned int i = 0; i < e_TouchType_SIZE; i++) {
    lastTouchTeamIDs[i] = -1;
  }
  lastTouchTeamID = -1;
  lastGoalScorer = 0;
  bestPossessionTeamID = -1;
  SetMatchPhase(Carreira::Get().Comeco() >= 45 ? e_MatchPhase_2ndHalf : e_MatchPhase_PreMatch);  // quem sai do banco entra com o jogo andando

  gameSequenceInfo = GetScheduler()->GetTaskSequenceInfo("game");

  previousProcessTime_ms = EnvironmentManager::GetInstance().GetTime_ms() - gameSequenceInfo.startTime_ms;
  previousPutTime_ms = EnvironmentManager::GetInstance().GetTime_ms() - gameSequenceInfo.startTime_ms;
  timeSincePreviousProcess_ms = 0;
  timeSincePreviousPut_ms = 0;


  // everybody hates him, this poor bloke

  Log(e_Notice, "Match", "Match", "Creating referee functionality");

  referee = new Referee(this);


  // GUI

  Log(e_Notice, "Match", "Match", "Creating GUI elements");

#ifndef GPFB_HEADLESS
  Gui2Root *root = menuTask->GetWindowManager()->GetRoot();

#ifdef __ANDROID__
  if (true)
#else
  if (NaPonte())
#endif
  radar = new Gui2Radar(menuTask->GetWindowManager(), "game_radar", 41, 84, 18, 14, this, matchData->GetTeamData(0)->GetColor1(), matchData->GetTeamData(0)->GetColor2(), matchData->GetTeamData(1)->GetColor1(), matchData->GetTeamData(1)->GetColor2());
  else
  radar = new Gui2Radar(menuTask->GetWindowManager(), "game_radar", 38, 78, 24, 18, this, matchData->GetTeamData(0)->GetColor1(), matchData->GetTeamData(0)->GetColor2(), matchData->GetTeamData(1)->GetColor1(), matchData->GetTeamData(1)->GetColor2());
  root->AddView(radar);
  radar->Show();

  tacticsDebug = 0;
  if (1 == 2) {
    tacticsDebug = new Gui2TacticsDebug(menuTask->GetWindowManager(), "game_tacticsdebug", 22, 1.3f, 56, 26, this);
    root->AddView(tacticsDebug);
    tacticsDebug->Show();

    const TeamTactics &tactics = matchData->GetTeamData(0)->GetTactics();
    const map_Properties *userMods = tactics.userProperties.GetProperties();
    map_Properties::const_iterator tacIter = userMods->begin();
    int i = 0;
    while (tacIter != userMods->end()) {
      printf("adding tactical debug item %s (%s)\n", (*tacIter).first.c_str(), (*tacIter).second.c_str());
      Vector3 color(sin(i * 0.7f) * 0.5 + 0.5, cos(i * 0.9f) * 0.5 + 0.5, sin(i * 1.1f) * 0.5 + 0.5);
      color = color.GetNormalized(0) * 255;
      color = color * 0.7f + Vector3(255, 255, 255) * 0.3f;
      Vector3 color1 = color * 0.6f;
      Vector3 color2 = color * 0.4f;
      Vector3 color3 = color * 1.0f;
      tacticsDebug->AddEntry((*tacIter).first, color1, color2, color3);
      tacIter++;
      i++;
    }
    tacticsDebug->Redraw();
  }

  scoreboard = new Gui2ScoreBoard(menuTask->GetWindowManager(), this);
  root->AddView(scoreboard);
  if (NaPonte()) scoreboard->Hide(); else scoreboard->Show(); // no celular e no PC o placar e da tela da carreira

  messageCaption = new Gui2Caption(menuTask->GetWindowManager(), "game_messages", 0, 0, 80, 8, "");
  messageCaption->SetTransparency(0.3f);
  root->AddView(messageCaption);
  messageCaptionRemoveTime_ms = actualTime_ms + 5000;

  perfCaption = new Gui2Caption(menuTask->GetWindowManager(), "game_perf_overlay", 1.0f, 1.0f, 50.0f, 3.5f, "FPS: --");
  perfCaption->SetColor(Vector3(50, 255, 50));
  perfCaption->SetOutlineColor(Vector3(0, 0, 0));
  perfCaption->SetTransparency(0.1f);
  root->AddView(perfCaption);
  if (!IsReleaseVersion()) perfCaption->Show(); // o celular ja mostra o FPS na propria interface
  else perfCaption->Hide();
  lastPerfUpdateTime_ms = 0;
#endif

  // for usage in destructor
#ifndef GPFB_HEADLESS
  scene3D = context->scene3D;
#endif


  // replays
#ifndef GPFB_HEADLESS
  Log(e_Notice, "Match", "Match", "Initialising replay data array");

  std::list < boost::intrusive_ptr<Spatial> > spatials;
  GetReplaySpatials(spatials);

  std::list < boost::intrusive_ptr<Spatial> >::iterator spatialIter = spatials.begin();
  while (spatialIter != spatials.end()) {
    ReplaySpatial *spatial = new ReplaySpatial(GetReplaySize_ms() / 10);
    spatial->spatial = *spatialIter;
    replay.push_back(spatial);
    spatialIter++;
  }
  replayBallTouchesNetFrames = boost::circular_buffer<ReplayBallTouchesNetFrame>(GetReplaySize_ms() / 10);
#endif

  excitement = 0.0f;

  lastBodyBallCollisionTime_ms = 0;

  gameOver = false;

  possessionSideHistory = new ValueHistory<float>(6000);

  Log(e_Notice, "Match", "Match", "Done creating match!");


  // light test

#ifndef GPFB_HEADLESS
  int maxTestLights = 0;
  if (maxTestLights > 0) {
    boost::intrusive_ptr<Light> lightTest[maxTestLights];
    for (int li = 0; li < maxTestLights; li++) {
      lightTest[li] = static_pointer_cast<Light>(ObjectFactory::GetInstance().CreateObject("testLight #" + int_to_str(li), e_ObjectType_Light));
      scene3D->CreateSystemObjects(lightTest[li]);
      lightTest[li]->SetShadow(false);
      lightTest[li]->SetType(e_LightType_Point);
      lightTest[li]->SetColor(Vector3(sin(li) * 0.5f + 0.5f, sin(li + 0.66f * pi) * 0.5f + 0.5f, sin(li * 1.33f * pi) * 0.5f + 0.5f));
      lightTest[li]->SetPosition(Vector3(sin(li / (float)maxTestLights * 2 * pi) * 40, cos(li / (float)maxTestLights * 2 * pi) * 30, 0.5f));
      lightTest[li]->SetRadius(8.0f);
      scene3D->AddObject(lightTest[li]);
    }
  }
#endif


  if (_positionLogging) positionLogFile.open("positions.log", std::ios::out);

  if (Verbose()) printf("ready..\n");
  sig_OnCreatedMatch(this);
  if (Verbose()) printf("set..\n");
#ifndef GPFB_HEADLESS
#ifndef __ANDROID__
  if (!NaPonte()) {
  LoadingMatchPage *loadingMatchPage = static_cast<LoadingMatchPage*>(menuTask->GetWindowManager()->GetPageFactory()->GetMostRecentlyCreatedPage());
  if (loadingMatchPage) {
    loadingMatchPage->Close();
  }
  }
#endif

#ifdef __ANDROID__
  JNIEnv *env = (JNIEnv *)SDL_AndroidGetJNIEnv();
  jobject activity = (jobject)SDL_AndroidGetActivity();
  if (env && activity) {
      jclass cls = env->GetObjectClass(activity);
      jmethodID mid = env->GetMethodID(cls, "setMatchMode", "(Z)V");
      if (mid) {
          env->CallVoidMethod(activity, mid, true);
      }
      env->DeleteLocalRef(cls);
      env->DeleteLocalRef(activity);
  }
#endif

#endif
  if (Verbose()) printf("loadingmatchpage closed\n");

  // Reset profiler so loading hiccups do not pollute gameplay 1% Low FPS telemetry
  PerformanceProfiler::GetInstance().ResetBenchmark();

  Carreira::Get().Comeca(this);

  if (matchData->IsTrainingMode()) {
    blunted::TrainingConfig tConfig;
    tConfig.type = (blunted::e_TrainingType)matchData->GetTrainingType();
    tConfig.humanTeamID = 0;
    trainingManager = new blunted::TrainingManager(this, tConfig);
  }
}

Match::~Match() {
}

void Match::Exit() {
  if (Verbose()) printf("exiting match.. ");

#ifdef __ANDROID__
  JNIEnv *env = (JNIEnv *)SDL_AndroidGetJNIEnv();
  jobject activity = (jobject)SDL_AndroidGetActivity();
  if (env && activity) {
      jclass cls = env->GetObjectClass(activity);
      jmethodID mid = env->GetMethodID(cls, "setMatchMode", "(Z)V");
      if (mid) {
          env->CallVoidMethod(activity, mid, false);
      }
      env->DeleteLocalRef(cls);
      env->DeleteLocalRef(activity);
  }
#endif

#ifndef GPFB_HEADLESS
  if (Verbose()) printf("\nscene3D tree before match Exit():\n");
  if (Verbose()) scene3D->PrintTree();
#endif


  delete possessionSideHistory;

  anims.reset();
  teams[0]->Exit();
  teams[1]->Exit();
  delete teams[0];
  delete teams[1];
  delete officials;
  delete ball;
  delete referee;
  if (trainingManager) {
    delete trainingManager;
    trainingManager = nullptr;
  }
  delete matchData;
#ifndef GPFB_HEADLESS
  menuTask->SetMatchData(0);
#endif

  for (unsigned int i = 0; i < mentalImages.size(); i++) {
    delete mentalImages.at(i);
  }
  mentalImages.clear();

#ifndef GPFB_HEADLESS
  for (unsigned int i = 0; i < replay.size(); i++) {
    delete replay.at(i);
  }
#endif

  fullbodyNode->Exit();
  fullbodyNode.reset();

#ifndef GPFB_HEADLESS
  messageCaption->Hide();
#endif

#ifndef GPFB_HEADLESS
  // remove, don't delete, because main.cpp is owner
  GetDynamicNode()->RemoveObject(context->greenPilon);
  GetDynamicNode()->RemoveObject(context->bluePilon);
  GetDynamicNode()->RemoveObject(context->yellowPilon);
  GetDynamicNode()->RemoveObject(context->redPilon);
  GetDynamicNode()->RemoveObject(context->smallDebugCircle1);
  GetDynamicNode()->RemoveObject(context->smallDebugCircle2);
  GetDynamicNode()->RemoveObject(context->largeDebugCircle);
#endif

#ifndef GPFB_HEADLESS
  scene3D->DeleteNode(GetDynamicNode());
  scene3D->DeleteNode(stadiumNode);
  scene3D->DeleteNode(goalsNode);

  scene3D->DeleteObject(crowd01);
  scene3D->DeleteObject(crowd02);
  if (torcida) torcida->Solta();
#endif

#ifndef GPFB_HEADLESS
  radar->Exit();
  delete radar;
  if (tacticsDebug) {
    tacticsDebug->Exit();
    delete tacticsDebug;
  }

  scoreboard->Exit();
  delete scoreboard;

  if (perfCaption) {
    perfCaption->Exit();
    delete perfCaption;
    perfCaption = 0;
  }
  PerformanceProfiler::GetInstance().DumpBenchmarkReport();
#endif

  animPositionCache.clear();

#ifndef GPFB_HEADLESS
  menuTask.reset();
#endif
#ifndef GPFB_HEADLESS
  if (Verbose()) printf("remaining tree (should be none):\n");
  if (Verbose()) scene3D->PrintTree();
  if (Verbose()) printf("done printing\n");
#endif

  if (Verbose()) printf("done\n");

/*
  if (missingAnims.size() > 0) {
    printf("*** MISSING ANIMS ***\n");
    std::sort(missingAnims.begin(), missingAnims.end());
    for (unsigned int i = 0; i < missingAnims.size(); i++) {
      //printf("[%i times] dir %f, %f, %f; velo %i; bodydir(abs) %f, %f, %f\n", missingAnims.at(i).timesMissed, missingAnims.at(i).outgoingDirection.coords[0], missingAnims.at(i).outgoingDirection.coords[1], missingAnims.at(i).outgoingDirection.coords[2], missingAnims.at(i).outgoingVelocity, missingAnims.at(i).outgoingBodyDirectionAbs.coords[0], missingAnims.at(i).outgoingBodyDirectionAbs.coords[1], missingAnims.at(i).outgoingBodyDirectionAbs.coords[2]);
      printf("[%i times] dir %i; velo %i; bodydir(rel) %i; average difference: %i\n", missingAnims.at(i).timesMissed, int(round(missingAnims.at(i).outgoingDirection.GetAngle2D(Vector3(0, -1, 0)) / pi * 180.0f)), missingAnims.at(i).outgoingVelocity, int(round(missingAnims.at(i).outgoingBodyDirection.GetAngle2D(Vector3(0, -1, 0)) / pi * 180.0f)), int(round(missingAnims.at(i).angleDifference / pi * 180.0f)));
    }
    printf("*********************\n");
    missingAnims.clear();
  }
*/

  if (_positionLogging) positionLogFile.close();

  sig_OnExitedMatch(this);
}

#ifndef GPFB_HEADLESS
void Match::SetRandomSunParams() {

  if (Verbose()) printf("setting random sun params\n");

  float brightness = 1.0f;

  Vector3 sunPos = Vector3(-1.2f, 0.4f, 1.0f); // sane default
  float averageHeightMultiplier = 1.3f;
  sunPos = Vector3(clamp(random(-1.7f, 1.7f), -1.0, 1.0), clamp(random(-1.7f, 1.7f), -1.0, 1.0), averageHeightMultiplier);
  sunPos.Normalize();
  if (random(0, 1) > 0.5f && sunPos.coords[1] > 0.25f) sunPos.coords[1] = -sunPos.coords[1]; // sun more often on (default) camera side (coming from front == clearer lighting on players)
  sunNode->GetObject("sun")->SetPosition(sunPos * 10000.0f);

  float defaultRadius = 1000000.0f;
  float sunRadius = defaultRadius;
  static_pointer_cast<Light>(sunNode->GetObject("sun"))->SetRadius(sunRadius);

  Vector3 sunColorNoon(0.9, 0.8, 1.0); sunColorNoon *= 1.4f;
  Vector3 sunColorDusk(1.4, 0.9, 0.7); sunColorDusk *= 1.2f;

  float noonBias = pow(NormalizedClamp(sunPos.coords[2], 0.5f, 1.0f), 1.2f);
  Vector3 sunColor = sunColorNoon * noonBias + sunColorDusk * (1.0f - noonBias);

  Vector3 randomAddition(random(-0.1, 0.1), random(-0.1, 0.1), random(-0.1, 0.1));
  randomAddition *= 1.2f;
  sunColor += randomAddition;

  if (Verbose()) printf("sunlight noonbias: %f, random addition: ", noonBias);
  if (Verbose()) randomAddition.Print();

  static_pointer_cast<Light>(sunNode->GetObject("sun"))->SetColor(sunColor * brightness);

  // os sorteios acima continuam sendo feitos: saem do mesmo gerador que decide os lances
  if (g_campo.Nova()) LuzDaHora(Carreira::Get().Hora());
}

// Sol, cor do ceu e refletores conforme o relogio da carreira. As contas do sol sao as da cidade (Cidade::Hora), para o
// ceu do estadio combinar com o da rua. A hora vem uma vez, antes do primeiro quadro, e nao muda durante o jogo.
void Match::LuzDaHora(float m) {
  auto suave = [](float a, float b, float x) { x = clamp((x - a) / (b - a), 0.0f, 1.0f); return x * x * (3 - 2 * x); };
  float t = clamp((m - 350) / (1115 - 350), 0.0f, 1.0f), dia = suave(335, 420, m) * (1 - suave(1050, 1135, m)), baixo = 1 - suave(0.05f, 0.55f, std::sin(t * pi));  // a tarde doura um pouco mais cedo que na rua
  float acesos = std::max(suave(1035, 1120, m), 1 - suave(345, 425, m));
  bool noite = acesos > 0.6f;
  Vector3 s, cor;
  if (!noite) { s = Vector3(std::cos(t * pi) * 0.85f, -0.55f, std::sin(t * pi) * 0.95f + 0.13f); cor = Vector3(1.30f, 1.14f - baixo * 0.40f, 0.96f - baixo * 0.62f) * 0.95f * (0.12f + dia * 0.88f); }
  else { s = Vector3(-0.14f, -0.27f, 1.0f); cor = Vector3(1.00f, 1.04f, 1.10f) * 1.02f * acesos; }  // do alto, para a cobertura nao fazer sombra no gramado
  const float q = Carreira::Get().Ligada() ? Carreira::Get().Chuva() : 0;   // ceu fechado: menos sol, luz mais espalhada. So a imagem: a bola corre igual
  if (q > 0 && !noite) cor = (cor * 0.45f + Vector3(0.62f, 0.66f, 0.72f) * (0.45f * (0.12f + dia * 0.88f))) * (1 - 0.45f * q);
  s.Normalize();
  sunNode->GetObject("sun")->SetPosition(s * 10000.0f);
  static_pointer_cast<Light>(sunNode->GetObject("sun"))->SetColor(cor);
  g_campo.noite = 1 - dia; g_campo.poente = baixo * dia; g_campo.luzCeu = 0.055f + 0.245f * dia + 0.075f * acesos;
  if (q > 0) { g_campo.poente *= 1 - 0.8f * std::min(1.0f, q * 1.5f); g_campo.luzCeu += 0.10f * q * dia; if (!noite) acesos = std::max(acesos, 0.30f * q); }
  { const char *lv = std::getenv("VDC_LEVE"), *lh = std::getenv("VDC_H"); const bool alta = !(lv && lv[0] == '1'), leve = !alta && lh && atoi(lh) == 540; const std::string b = Carreira::Get().Ligada() ? Carreira::Get().Bordas() : "auto";
    g_efeitos = EstadoEfeitos(); g_efeitos.chuva = q; g_efeitos.base = leve ? 1 : alta ? 3 : 2; g_efeitos.baseBordas = b == "sim" || (b == "auto" && !leve) ? 1 : 0; g_efeitos.fixas = b != "auto"; g_efeitos.Aplica();
    if (g_campo.cenario) { const std::string c = Cenario::Escolha(); const float X = c == "bairro" ? 40 : c == "grande" ? 47 : 66, Y = c == "bairro" ? 37.6f : c == "grande" ? 40 : c == "ct" ? 52 : 50, Z = c == "bairro" ? 9.5f : c == "grande" ? 27 : c == "ct" ? 14 : 25; for (int i = 0; i < 4; i++) { g_efeitos.torres[i * 3] = i & 1 ? X : -X; g_efeitos.torres[i * 3 + 1] = i & 2 ? Y : -Y; g_efeitos.torres[i * 3 + 2] = Z; } g_efeitos.haTorres = c != "grande"; } }
  g_campo.refletor = noite ? 1.0f : 0.0f; g_campo.apoio = noite ? 0.0f : std::max(acesos, 0.11f * g_campo.poente);  // claridade minima quando a arquibancada tapa o sol baixo
}

void Match::RandomizeAdboards(boost::intrusive_ptr<Node> stadiumNode) {

  if (Verbose()) printf("randomizing adboards..\n");


  // collect texture files

  DirectoryParser parser;
  std::vector<std::string> files;
  parser.Parse("media/textures/adboards", "png", files, false);

  std::vector < boost::intrusive_ptr < Resource<Surface> > > adboardSurfaces;
  for (unsigned int i = 0; i < files.size(); i++) {
    Log(e_Notice, "Match", "RandomizeAdboards", "loading adboard file " + files.at(i));
    adboardSurfaces.push_back(ResourceManagerPool::GetInstance().GetManager<Surface>(e_ResourceType_Surface)->Fetch(files.at(i)));
  }
  if (Verbose()) printf("%lu adboards loaded (out of %lu files)\n", adboardSurfaces.size(), files.size());
  if (adboardSurfaces.empty()) return;


  // collect adboard geoms

  std::list < boost::intrusive_ptr<Geometry> > stadiumGeoms;
  stadiumNode->GetObjects<Geometry>(e_ObjectType_Geometry, stadiumGeoms, true);
  if (Verbose()) printf("number of stadium objects: %lu\n", stadiumGeoms.size());


  // replace

  std::list < boost::intrusive_ptr<Geometry> >::const_iterator stadiumGeomsIter = stadiumGeoms.begin();
  while (stadiumGeomsIter != stadiumGeoms.end()) {

    boost::intrusive_ptr<Geometry> geomObject = *stadiumGeomsIter;
    assert(geomObject != boost::intrusive_ptr<Object>());
    boost::intrusive_ptr< Resource<GeometryData> > adboardGeom = geomObject->GetGeometryData();

    adboardGeom->resourceMutex.lock();

    std::vector < MaterializedTriangleMesh > &tmesh = adboardGeom->GetResource()->GetTriangleMeshesRef();

    for (unsigned int i = 0; i < tmesh.size(); i++) {
      if (tmesh.at(i).material.diffuseTexture != boost::intrusive_ptr< Resource<Surface> >()) {
        std::string identString = tmesh.at(i).material.diffuseTexture->GetIdentString();
        //printf("%s\n", identString.c_str());
        if (identString.find("ad_placeholder") == 0) {
          tmesh.at(i).material.diffuseTexture = adboardSurfaces.at(int(floor(random(0, adboardSurfaces.size() - 1.001f))));
          tmesh.at(i).material.specular_amount = 0.2f;
          tmesh.at(i).material.shininess = 0.1f;
        }
      } else if (Verbose()) printf("no diffuse texture\n");
    }

    adboardGeom->resourceMutex.unlock();

    geomObject->OnUpdateGeometryData();

    stadiumGeomsIter++;
  }

}
#endif

#ifndef GPFB_HEADLESS
void Match::UpdateControllerSetup() {

  // remove current gamers
  teams[0]->DeleteHumanGamers();
  teams[1]->DeleteHumanGamers();

  // add new
  const std::vector<SideSelection> sides = menuTask->GetControllerSetup();
  for (unsigned int i = 0; i < sides.size(); i++) {
    if (sides.at(i).side != 0) {
      int teamID = int(round(sides.at(i).side * 0.5 + 0.5));
      teams[teamID]->AddHumanGamer(controllers.at(sides.at(i).controllerID), (e_PlayerColor)i); // todo: proper color
      //printf("team id %i, %i\n", teamID, sides.at(i).controllerID);
    }
  }

  if (std::getenv("VDC_HUMANO")) { static HumanoFalso *h = 0; h = new HumanoFalso(this); humanoFalso = h; teams[0]->DeleteHumanGamers(); teams[1]->DeleteHumanGamers(); teams[0]->AddHumanGamer(h, e_PlayerColor_Blue); return; }  // teste: humano de mentira no time 0
  if (std::getenv("VDC_ROBO")) { // teste: computador contra computador
    teams[0]->DeleteHumanGamers();
    teams[1]->DeleteHumanGamers();
    return;
  }

#ifdef __ANDROID__
  if (teams[0]->GetHumanGamerCount() == 0 && controllers.size() > 0) {
    int controllerIdx = (controllers.size() > 1) ? 1 : 0;
    teams[0]->AddHumanGamer(controllers.at(controllerIdx), e_PlayerColor_Blue);
    Log(e_Notice, "Match", "UpdateControllerSetup", "Android fallback: Assigned Team 0 human controller to index " + int_to_str(controllerIdx));
  }
#endif
}

void Match::SpamMessage(const std::string &msg, int time_ms) {
  messageCaption->SetCaption(msg);
  float w = messageCaption->GetTextWidthPercent();
  messageCaption->SetPosition(50 - w * 0.5f, 14); // abaixo da barra do topo
  messageCaption->Show();
  messageCaptionRemoveTime_ms = actualTime_ms + time_ms;
}
#else
void Match::SpamMessage(const std::string &msg, int time_ms) {}
#endif

Player *Match::GetPlayer(int playerID) {
  for (int t = 0; t < 2; t++) {
    for (unsigned int p = 0; p < teams[t]->GetAllPlayers().size(); p++) {
      if (teams[t]->GetAllPlayers().at(p)->GetID() == playerID) {
        return teams[t]->GetAllPlayers().at(p);
      }
    }
  }

  assert(1 == 2); // shouldn't be here ;)
  return 0;
}

void Match::GetAllTeamPlayers(int teamID, std::vector<Player*> &players) {
  teams[teamID]->GetAllPlayers(players);
}

void Match::GetActiveTeamPlayers(int teamID, std::vector<Player*> &players) {
  teams[teamID]->GetActivePlayers(players);
}

void Match::GetOfficialPlayers(std::vector<PlayerBase*> &players) {
  officials->GetPlayers(players);
}

const MentalImage *Match::GetMentalImage(int history_ms) {
  if (mentalImages.empty()) {
    MentalImage *freshSnapshot = new MentalImage(this);
    freshSnapshot->TakeSnapshot();
    mentalImages.push_back(freshSnapshot);
  }

  int index = int(round((float)history_ms / 10.0));
  if (index >= (signed int)mentalImages.size()) index = (signed int)mentalImages.size() - 1;
  if (index < 0) index = 0;

  mentalImages.at(index)->SetTimeStampNeg_ms(index * 10.0f);

  return mentalImages.at(index);
}

void Match::UpdateLatestMentalImageBallPredictions() {
  if (mentalImages.size() > 0) mentalImages.at(0)->UpdateBallPredictions();
}

void Match::ResetSituation(const Vector3 &focusPos) {
#ifndef GPFB_HEADLESS
  camPos.clear();
#endif
  SetBallRetainer(0);
  SetGoalScored(false);
  for (unsigned int i = 0; i < mentalImages.size(); i++) {
    delete mentalImages[i];
  }
  mentalImages.clear();

  MentalImage *freshSnapshot = new MentalImage(this);
  freshSnapshot->TakeSnapshot();
  mentalImages.push_back(freshSnapshot);

  goalScored = false;
  ballIsInGoal = false;
  for (unsigned int i = 0; i < e_TouchType_SIZE; i++) {
    lastTouchTeamIDs[i] = -1;
  }
  lastTouchTeamID = -1;
  lastGoalScorer = 0;
  bestPossessionTeamID = -1;

  possessionSideHistory->Clear();

  lastBodyBallCollisionTime_ms = 0;

  ball->ResetSituation(focusPos);
  teams[0]->ResetSituation(focusPos);
  teams[1]->ResetSituation(focusPos);

  // reset temporalsmoother vars
  // todo: not sure if we may access buf_ vars here
/*
  buf_cameraOrientation.Clear();
  buf_cameraNodeOrientation.Clear();
  buf_cameraNodePosition.Clear();
  buf_cameraFOV.Clear();
*/
}

void Match::SetMatchPhase(e_MatchPhase newMatchPhase) {
  matchPhase = newMatchPhase;
  if (matchPhase == e_MatchPhase_1stHalf)           matchTime_ms = (unsigned long)(Carreira::Get().Comeco() * 60000);
  else if (matchPhase == e_MatchPhase_2ndHalf)      matchTime_ms = (unsigned long)(std::max(45.0f, Carreira::Get().Comeco()) * 60000);
  else if (matchPhase == e_MatchPhase_1stExtraTime) matchTime_ms = 5400000;
  else if (matchPhase == e_MatchPhase_2ndExtraTime) matchTime_ms = 6300000;
  else if (matchPhase == e_MatchPhase_Penalties)    matchTime_ms = 7200000;

  if (matchPhase == e_MatchPhase_2ndHalf) {
    teams[0]->RelaxFatigue(0.05f);
    teams[1]->RelaxFatigue(0.05f);
  }
}

signed int Match::GetBestPossessionTeamID() {
  return bestPossessionTeamID;
}

void Match::GameOver() {
  if (!gameOver) Log(e_Notice, "Match", "GameOver", "fim de jogo aos " + int_to_str(matchTime_ms / 60000));
  gameOver = true;
}

#ifndef GPFB_HEADLESS
void Match::GetCameraParams(float &zoom, float &height, float &fov, float &angleFactor) {
  zoom = cameraUserZoom;
  height = cameraUserHeight;
  fov = cameraUserFOV;
  angleFactor = cameraUserAngleFactor;
}

void Match::SetCameraParams(float zoom, float height, float fov, float angleFactor) {
  cameraUserZoom = zoom;
  cameraUserHeight = height;
  cameraUserFOV = fov;
  cameraUserAngleFactor = angleFactor;
}

bool Match::CameraAtras() const {
  return Carreira::Get().Atras() || (trainingManager && trainingManager->IsPlayerCamActive()) || camCobrancaAte_ms > actualTime_ms;
}

bool Match::NaTela(const Vector3 &ponto, float &x, float &y) {
  Vector3 tela = GetContext()->graphicsSystem->GetContextSize();
  Vector3 rel; float f;
  { boost::mutex::scoped_lock l(travaTela); if (telaFov <= 0) return false; f = 1.0f / tan(telaFov * pi / 360.0f); rel = ponto - telaPos; rel.Rotate(telaRot.GetInverse()); }  // copia da camera: a tela nunca espera pelo motor
  if (rel.coords[2] > -0.1f) return false; // atras da camera
  x = (rel.coords[0] * f / (tela.coords[0] / tela.coords[1])) / -rel.coords[2] * 0.5f + 0.5f;
  y = 0.5f - (rel.coords[1] * f) / -rel.coords[2] * 0.5f;
  return true;
}

bool Match::PontoDaTela(float x, float y, Vector3 &ponto, bool &noGol) {
  Vector3 tela = GetContext()->graphicsSystem->GetContextSize();
  float t = tan(camera->GetFOV() * pi / 360.0f);
  Vector3 dir((x * 2.0f - 1.0f) * t * (tela.coords[0] / tela.coords[1]), (1.0f - y * 2.0f) * t, -1.0f);
  dir.Rotate(camera->GetDerivedRotation());
  Vector3 de = camera->GetDerivedPosition();
  noGol = false;

  // cruza o plano do gol adversario?
  float golX = teams[1]->GetSide() * pitchHalfW;
  if (fabs(dir.coords[0]) > 0.0001f) {
    float k = (golX - de.coords[0]) / dir.coords[0];
    Vector3 p = de + dir * k;
    if (k > 0 && fabs(p.coords[1]) < goalHalfWidth + 1.2f && p.coords[2] > -0.6f && p.coords[2] < goalHeight + 0.8f) {
      ponto = Vector3(golX, p.coords[1], std::max(p.coords[2], 0.25f));
      noGol = true;
      return true;
    }
  }

  // dedo nao e mouse: terminar perto do gol na tela tambem vale, puxando para dentro das traves
  float x1, y1, x2, y2;
  if (NaTela(Vector3(golX, -goalHalfWidth, goalHeight), x1, y1) && NaTela(Vector3(golX, goalHalfWidth, 0), x2, y2)) {
    float u = (x - x1) / (fabs(x2 - x1) < 0.001f ? 0.001f : x2 - x1); // 0 = trave -y, 1 = trave +y
    float foraX = std::max(std::max(std::min(x1, x2) - x, x - std::max(x1, x2)), 0.0f);
    float foraY = std::max(std::max(std::min(y1, y2) - y, y - std::max(y1, y2)), 0.0f);
    if (foraX < 0.05f && foraY < 0.10f) {
      float v = clamp((y2 - y) / (fabs(y2 - y1) < 0.001f ? 0.001f : y2 - y1), 0.12f, 0.85f);
      ponto = Vector3(golX, (clamp(u, 0.06f, 0.94f) * 2.0f - 1.0f) * goalHalfWidth, v * goalHeight);
      noGol = true;
      return true;
    }
  }

  bool longe = dir.coords[2] > -0.02f;
  if (!longe) {
    ponto = (de + dir * (-de.coords[2] / dir.coords[2])).Get2D();
    longe = fabs(ponto.coords[0]) > pitchHalfW + 8.0f || fabs(ponto.coords[1]) > pitchHalfH + 8.0f;
  }
  if (longe) { // apontou para fora do campo ou para a arquibancada: bola longa naquela direcao
    ponto = ball->Predict(0).Get2D() + dir.Get2D().GetNormalized(Vector3(teams[1]->GetSide(), 0, 0)) * 30.0f;
    ponto.coords[0] = clamp(ponto.coords[0], -pitchHalfW, pitchHalfW);
    ponto.coords[1] = clamp(ponto.coords[1], -pitchHalfH, pitchHalfH);
    return true;
  }
  ponto.coords[0] = clamp(ponto.coords[0], -pitchHalfW, pitchHalfW);
  ponto.coords[1] = clamp(ponto.coords[1], -pitchHalfH, pitchHalfH);
  return true;
}

// Um solavanco curto, que some em meio segundo
void Match::Treme() {
  if (tremida <= 0) return; const float t = goalScoredTimer * 0.001f, f = 0.016f * tremida * tremida; tremida = IsGoalScored() ? tremida - 0.018f : 0; Quaternion a, b; a.SetAngleAxis(f * std::sin(t * 61), Vector3(1, 0, 0)); b.SetAngleAxis(f * 0.8f * std::sin(t * 47 + 1), Vector3(0, 0, 1));
  cameraOrientation = cameraOrientation * a; cameraNodeOrientation = cameraNodeOrientation * b;
}

void Match::Aponta(const Vector3 &de, const Vector3 &para, float fov) {
  const Vector3 d = para - de; const float l = std::max(0.01f, d.GetLength());
  cameraNodePosition = de; cameraNodeOrientation.SetAngleAxis(d.GetAngle2D() + 1.5f * pi, Vector3(0, 0, 1)); cameraOrientation.SetAngleAxis(0.5f * pi + std::asin(d.coords[2] / l), Vector3(1, 0, 0)); cameraFOV = fov; cameraNearCap = 0.5f; cameraFarCap = 300.0f;
}

// Depois do gol: um instante olhando a rede, com uma tremida curta; o autor comemorando; e o lance de novo. Cabe tudo nos seis
// segundos que o juiz ja esperava, e o jogo continua andando por baixo. Se algo faltar, fica a camera de sempre
bool Match::CameraDoGol() {
  if (!cinema || !IsGoalScored() || trainingManager) { if (golCamera) { camNova = true; replayEm_ms = 0; } golCamera = false; return false; }
  const long t = goalScoredTimer, DE = 2700, ATE = 6100;
  if (!golCamera) { golCamera = true; golNo_ms = actualTime_ms; pulouReplay = false; tremida = 1; golAlvo = cameraNodePosition; golGiro = 0; }
  if (t >= ATE) { replayEm_ms = 0; camNova = true; return false; }

  if (replaySozinho && t >= DE && !pulouReplay && bolaVista.size() > 300) { // ---------- replay ----------
    if (t > DE + 400) { const UserEventManager &u = UserEventManager::GetInstance(); for (int b = 0; b < 6; b++) if (u.GetJoyButtonState(0, b)) { pulouReplay = true; camNova = true; replayEm_ms = 0; return false; } }
    const float k = (t - DE) / (float)(ATE - DE); const float q = k < 0.62f ? -2300 + k / 0.62f * 2000 : -300 + (k - 0.62f) / 0.38f * 650;   // no fim, camera lenta
    const long agora = actualTime_ms; const long quando = (long)golNo_ms + (long)q; const int atras = (int)((agora - quando) / 10); if (atras < 0 || atras >= (int)bolaVista.size()) return false;
    if (t == DE) SpamMessage("REPLAY", 3000);
    replayEm_ms = std::max(10L, quando);
    const Vector3 b = bolaVista[bolaVista.size() - 1 - atras]; const int i0 = std::max(0, (int)bolaVista.size() - 1 - (int)((agora - (long)golNo_ms + 2300) / 10)); const Vector3 saiu = bolaVista[i0], entrou = bolaVista[std::max(0, (int)bolaVista.size() - 1 - (int)((agora - (long)golNo_ms) / 10))];
    const float lado = signSide(entrou.coords[0]), canto = saiu.coords[1] > entrou.coords[1] ? -1.0f : 1.0f; const Vector3 de(lado * (pitchHalfW - 7.5f + 2.5f * k), canto * (15.5f - 3.5f * k), 2.5f);   // na lateral da pequena area, do lado contrario ao chute
    if (t == DE) golAlvo = b; golAlvo = golAlvo * 0.90f + b * 0.10f;
    const float longe = (golAlvo - de).GetLength(); Aponta(de, golAlvo + Vector3(0, 0, 0.35f), clamp(62.0f - longe * 0.75f, 34.0f, 56.0f)); return true;
  }
  replayEm_ms = 0;

  // ---------- comemoracao ----------
  Player *autor = lastGoalScorer; const bool contra = autor && autor->GetTeamID() != lastGoalTeamID; if (!autor || contra || t < 650) return false;   // a camera do jogo mostra a bola entrando
  if (t == 650) { golAlvo = cameraNodePosition; if ((golAlvo - autor->GetPosition()).GetLength() > 18) golAlvo = autor->GetPosition() + (golAlvo - autor->GetPosition()).Get2D().GetNormalized(Vector3(0, -1, 0)) * 11.0f + Vector3(0, 0, 3.2f);   // de longe, corta em vez de atravessar o campo
    const Vector3 d = cameraNodePosition - autor->GetPosition(); golGiro = d.GetAngle2D(); }
  golGiro += 0.0022f; const Vector3 p = autor->GetPosition() + Vector3(0, 0, 1.0f); const float s = clamp((t - 650) / 900.0f, 0.0f, 1.0f), k = s * s * (3 - 2 * s), dist = 6.2f; Vector3 quer = p + Vector3(std::cos(golGiro), std::sin(golGiro), 0) * dist + Vector3(0, 0, 0.75f);
  golAlvo = golAlvo * (1 - 0.055f * k) + quer * (0.055f * k); const Vector3 frente = camera2DForward.GetNormalized(Vector3(1, 0, 0)) * 12.0f; Aponta(golAlvo, (golAlvo + frente - Vector3(0, 0, 2.2f)) * (1 - k) + p * k, 48.0f - 10.0f * k);
  return true;
}

// Chega mais perto quando o lance pede: bola dominada perto do gol, chute a caminho, bola na area. Devagar na ida e na volta
void Match::Aproxima(bool atras) {
  if (!cinema) return; const float lado = teams[1]->GetSide(); const Vector3 b = ball->Predict(0), gol(lado * pitchHalfW, 0, 0), nossoGol(-lado * pitchHalfW, 0, 0); float quer = 0;
  if (IsInPlay() && !IsInSetPiece()) {
    const float d = (gol - b).Get2D().GetLength(), dn = (nossoGol - b).Get2D().GetLength(); const bool nossa = GetBestPossessionTeamID() == 0; Player *eu = Carreira::Get().Atleta(); const bool tenho = eu && (eu->GetPosition() - b.Get2D()).GetLength() < 3.0f;
    if (nossa) quer = clamp((27.0f - d) / 9.0f, 0.0f, 1.0f) * (tenho || !atras ? 1.0f : 0.55f); else quer = 0.45f * clamp((20.0f - dn) / 8.0f, 0.0f, 1.0f);
    const Vector3 v = ball->GetMovement(); if (v.Get2D().GetLength() > 14 && v.GetNormalized(0).GetDotProduct((gol - b).GetNormalized(0)) > 0.93f && d < 34) quer = 1;
  } else if (miraAtiva) quer = 1;
  perto += clamp(quer - perto, -0.0055f, 0.0075f);   // por passo de 10 ms: vai em um segundo e meio, volta em dois
  const float k = perto * perto * (3 - 2 * perto);
  if (atras) { const Vector3 olha = camera2DForward; cameraNodePosition += olha * (1.55f * k) - Vector3(0, 0, 0.55f * k); cameraFOV -= 2.6f * k; } else cameraFOV *= 1.0f - 0.09f * k;
}

void Match::UpdateIngameCamera() {
  if (CameraDoGol()) { if (tremida > 0) tremida = 0; return; }
  // cobranca nossa perto do gol: camera atras da bola e alvo na tela
  const RefereeBuffer &apito = referee->GetBuffer();
  miraAtiva = apito.active && inSetPiece && apito.teamID == 0 &&
              (apito.desiredSetPiece == e_SetPiece_Penalty ||
               (apito.desiredSetPiece == e_SetPiece_FreeKick && (Vector3(teams[1]->GetSide() * pitchHalfW, 0, 0) - apito.restartPos).GetLength() < 36.0f));
  if (miraAtiva) camCobrancaAte_ms = actualTime_ms + 1800;

  if (CameraAtras()) {
    float oppSide = teams[1]->GetSide();
    Vector3 goalTarget(oppSide * pitchHalfW, 0.0f, 1.0f);
    Vector3 currentBallPos = ball->Predict(0);

    const bool atras = Carreira::Get().Atras();
    blunted::e_TrainingType drill = camCobrancaAte_ms > actualTime_ms || (!trainingManager && !atras) ? blunted::e_TrainingType_FreeKick : atras ? blunted::e_TrainingType_FreePlay : trainingManager->GetDrill();

    if (drill == blunted::e_TrainingType_FreeKick || drill == blunted::e_TrainingType_Penalty) {
      // Behind-the-kicker set-piece view (focused on wall & goal)
      Player *taker = referee->GetBuffer().taker;
      if (!taker) taker = GetDesignatedPossessionPlayer();
      Vector3 kickerPos = taker ? taker->GetPosition() : currentBallPos;

      float ballTravelDist = (currentBallPos - kickerPos).GetLength();
      if (ballTravelDist > 1.5f && currentBallPos.coords[0] * oppSide > kickerPos.coords[0] * oppSide) {
        goalTarget = goalTarget * 0.3f + currentBallPos * 0.7f;
      }

      Vector3 toGoal = (goalTarget - kickerPos).GetNormalized(Vector3(oppSide, 0, 0));
      Vector3 camPosDesired = kickerPos - toGoal * 7.0f + Vector3(0, 0, 2.3f);

      cameraNodePosition = cameraNodePosition * 0.82f + camPosDesired * 0.18f;

      Vector3 aimVector = (goalTarget + Vector3(0, 0, 0.5f)) - cameraNodePosition;
      float aimAngle2D = aimVector.GetAngle2D();
      cameraOrientation.SetAngleAxis(0.47f * pi, Vector3(1, 0, 0));
      cameraNodeOrientation.SetAngleAxis(aimAngle2D + 1.5f * pi, Vector3(0, 0, 1));
      cameraFOV = 36.0f;
      cameraNearCap = 0.5f;
      cameraFarCap = 250.0f;
      camera2DForward = aimVector.Get2D().GetNormalized(Vector3(oppSide, 0.0f, 0.0f));
      return;

    } else if (drill == blunted::e_TrainingType_Corner) {
      // Corner delivery view (behind corner taker angled into penalty box)
      Player *taker = referee->GetBuffer().taker;
      if (!taker) taker = GetDesignatedPossessionPlayer();
      Vector3 kickerPos = taker ? taker->GetPosition() : currentBallPos;

      Vector3 boxTarget = goalTarget + Vector3(-oppSide * 6.0f, 0, 1.0f);
      float ballTravelDist = (currentBallPos - kickerPos).GetLength();
      if (ballTravelDist > 2.0f) {
        boxTarget = boxTarget * 0.4f + currentBallPos * 0.6f;
      }

      Vector3 toBox = (boxTarget - kickerPos).GetNormalized(Vector3(oppSide, 0, 0));
      Vector3 camPosDesired = kickerPos - toBox * 7.5f + Vector3(0, 0, 2.8f);

      cameraNodePosition = cameraNodePosition * 0.82f + camPosDesired * 0.18f;

      Vector3 aimVector = (boxTarget + Vector3(0, 0, 0.6f)) - cameraNodePosition;
      float aimAngle2D = aimVector.GetAngle2D();
      cameraOrientation.SetAngleAxis(0.46f * pi, Vector3(1, 0, 0));
      cameraNodeOrientation.SetAngleAxis(aimAngle2D + 1.5f * pi, Vector3(0, 0, 1));
      cameraFOV = 40.0f;
      cameraNearCap = 0.5f;
      cameraFarCap = 280.0f;
      camera2DForward = aimVector.Get2D().GetNormalized(Vector3(oppSide, 0.0f, 0.0f));
      return;

    } else {
      if (atras) { // Rumo ao Estrelato: atras do atleta, virando sem pressa para a jogada
        Player *eu = Carreira::Get().Atleta(); Vector3 p = eu->GetPosition(), bola = (ball->Predict(250).Get2D() - p), eixo(oppSide, 0, 0), marca;
        float longe = (currentBallPos - p).Get2D().GetLength(); bool tenho = teams[0]->GetDesignatedTeamPossessionPlayer() == eu && longe < 3.0f;
        Vector3 quer = tenho || longe < 2.0f ? ((goalTarget - p).Get2D().GetNormalized(eixo) * 0.6f + eixo * 0.4f) : bola.GetNormalized(eixo) * 0.85f + eixo * 0.15f;
        if (Carreira::Get().ProximaMarca(marca)) quer = (marca - p).Get2D();
        float alvoGiro = quer.GetNormalized(eixo).GetAngle2D();
        if (camNova || (p - camVelho).GetLength() > 6.0f) { camGiro = alvoGiro; }
        float dif = alvoGiro - camGiro; while (dif > pi) dif -= 2 * pi; while (dif < -pi) dif += 2 * pi;
        float passo = clamp(dif * 2.4f, tenho ? -0.9f : -2.0f, tenho ? 0.9f : 2.0f); if (fabs(dif) < 0.07f) passo = 0;
        camGiro += passo * 0.01f;
        Vector3 olha(cos(camGiro), sin(camGiro), 0), fica = p - olha * 10.4f + Vector3(0, 0, 4.7f);
        fica.coords[0] = clamp(fica.coords[0], -pitchHalfW - 6.5f, pitchHalfW + 6.5f);
        fica.coords[1] = clamp(fica.coords[1], -pitchHalfH - 6.0f, pitchHalfH + 6.0f);
        if (camNova || (p - camVelho).GetLength() > 6.0f) camFica = fica; else camFica = camFica * 0.88f + fica * 0.12f;
        cameraNodePosition = camFica;
        camNova = false; camVelho = p;
        cameraOrientation.SetAngleAxis(0.425f * pi, Vector3(1, 0, 0));
        cameraNodeOrientation.SetAngleAxis(camGiro + 1.5f * pi, Vector3(0, 0, 1));
        cameraFOV = 48.0f; cameraNearCap = 0.5f; cameraFarCap = 300.0f;
        camera2DForward = olha;
        Aproxima(true); Treme();
        return;
      }

      // Free Play: 3rd-person follow cam tracking the active user-controlled player
      Player *activePlayer = GetDesignatedPossessionPlayer();
      if (!activePlayer || activePlayer->GetTeamID() != 0) activePlayer = teams[0]->GetDesignatedTeamPossessionPlayer(); // nunca atras do goleiro adversario
      Vector3 playerPos = activePlayer ? activePlayer->GetPosition() : currentBallPos;

      Vector3 toGoal = (goalTarget - playerPos).GetNormalized(Vector3(oppSide, 0, 0));
      Vector3 facingDir = activePlayer ? activePlayer->GetDirectionVec() : toGoal;

      // Blend looking mostly toward the opponent goal with subtle facing bias
      Vector3 lookDir = (toGoal * 0.70f + facingDir * 0.30f).GetNormalized(toGoal);

      Vector3 camPosDesired = playerPos - lookDir * 8.5f + Vector3(0, 0, 3.2f);
      camPosDesired.coords[0] = clamp(camPosDesired.coords[0], -pitchHalfW - 3.0f, pitchHalfW + 3.0f);
      camPosDesired.coords[1] = clamp(camPosDesired.coords[1], -pitchHalfH - 3.0f, pitchHalfH + 3.0f);

      // Smooth tracking towards player position
      cameraNodePosition = cameraNodePosition * 0.85f + camPosDesired * 0.15f;

      Vector3 lookTarget = playerPos + lookDir * 14.0f + Vector3(0, 0, 1.0f);
      float ballDist = (currentBallPos - playerPos).GetLength();
      if (ballDist > 3.0f && currentBallPos.coords[0] * oppSide > playerPos.coords[0] * oppSide) {
        // Track ball when shot towards goal or passed forward
        lookTarget = lookTarget * 0.4f + currentBallPos * 0.6f;
      }

      Vector3 aimVector = lookTarget - cameraNodePosition;
      float aimAngle2D = aimVector.GetAngle2D();
      cameraOrientation.SetAngleAxis(0.46f * pi, Vector3(1, 0, 0));
      cameraNodeOrientation.SetAngleAxis(aimAngle2D + 1.5f * pi, Vector3(0, 0, 1));
      cameraFOV = 42.0f;
      cameraNearCap = 0.5f;
      cameraFarCap = 300.0f;
      camera2DForward = aimVector.Get2D().GetNormalized(Vector3(oppSide, 0.0f, 0.0f));
      return;
    }
  }

  camera2DForward = Vector3(0.0f, 1.0f, 0.0f);

  // camera

  float fov;
  float zoom;
  float height;

  fov = 0.5f + cameraUserFOV * 0.5f;
  zoom = cameraUserZoom;
  height = cameraUserHeight * 1.5f;

  float zoomBase;
  if (zoom >= 0.356f) {
    zoomBase = 0.6f + zoom * 1.0f;
  } else {
    float t = std::max(0.0f, std::min(1.0f, zoom / 0.356f));
    zoomBase = 0.14f + t * (0.956f - 0.14f);
  }

  float playerBias = 0.6f + (1.0f - std::min(1.0f, zoomBase / 0.956f)) * 0.25f;
  Vector3 ballPos = ball->Predict(0) * (1.0f - playerBias) + GetDesignatedPossessionPlayer()->GetPosition() * playerBias;
  // look in possession player's direction
  ballPos += GetDesignatedPossessionPlayer()->GetDirectionVec() * (1.0f * std::min(1.0f, zoomBase / 0.6f));
  // look in possession team's attacking direction
  ballPos += Vector3(((teams[0]->GetFadingTeamPossessionAmount() - 1.0f) * -teams[0]->GetSide() + (teams[1]->GetFadingTeamPossessionAmount() - 1.0f) * -teams[1]->GetSide()) * 4.0f, 0, 0) * std::min(1.0f, zoomBase / 0.6f);

  if (Carreira::Get().Preso()) { // de lado: a bola manda, mas o seu atleta fica por perto no quadro
    Vector3 ate = (Carreira::Get().Atleta()->GetPosition() - ballPos).Get2D(); float l = ate.GetLength();
    if (l > 1) ballPos += ate * (std::min(l, 26.0f) * 0.38f / l);
  }
  ballPos.coords[2] *= 0.1f;

  float maxW = pitchHalfW * 0.84f * (1.0 / (zoom + 0.01f));// * (height * 0.75f + 0.25f);
  float maxH = pitchHalfH * 0.60f * (1.0 / (zoom + 0.01f)) * (height * 0.75f + 0.25f); // 0.52f
  if (fabs(ballPos.coords[0]) > maxW) ballPos.coords[0] = maxW * signSide(ballPos.coords[0]);
  if (fabs(ballPos.coords[1]) > maxH) ballPos.coords[1] = maxH * signSide(ballPos.coords[1]);

  Vector3 shudder = Vector3(random(-0.1f, 0.1f), random(-0.1f, 0.1f), 0) * (ball->GetMovement().GetLength() * 0.8f + 6.0f);
  shudder *= 0.2f * std::min(1.0f, zoomBase / 0.5f);
  camPos.push_back(ballPos + shudder * ((float)camPos.size() / (float)camPosSize));
  if (camPos.size() > camPosSize) camPos.pop_front();

  Vector3 average;
  std::deque<Vector3>::iterator camIter = camPos.begin();
  float count = 0;
  float indexSize = camPos.size();
  int index = 0;
  while (camIter != camPos.end()) {
    float weight = sin((index / indexSize - 0.3f) * 1.4f * pi) * 0.5f + 0.5f; // healthy mix of latest & middle | wa: sin((x / 100 - 0.3) * 1.4 * pi) * 0.5 + 0.5 | from x = 0 to 100
    weight *= pow(1.0f - index / indexSize, 0.3f); // sharp cutoff @ latest (because cameraperson can't 'foresee' the current moment that fast) | wa: (1.0 - x / 100) ^ 0.3 * (<prev formula>) | from x = 0 to 100
    average += (*camIter) * weight;
    count += weight;
    camIter++;
    index++;
  }

  average /= count;

  radian angleFac = 1.0f - cameraUserAngleFactor * 0.4f; // 0.0 == 90 degrees max, 1.0 == sideline view

  // normal cam

  int camMethod = 1; // 1 == wide, 2 == birds-eye, 3 == tele

  if (!IsGoalScored() || (IsGoalScored() && goalScoredTimer < 1000)) {

    if (camMethod == 1) {

      // wide cam

      zoom = zoomBase * (1.0f / fov);
      height = 4.0f + height * 10;

      float distRot = average.coords[1] / 800.0f;

      cameraOrientation.SetAngleAxis(distRot + (0.42f - height * 0.01f) * pi, Vector3(1, 0, 0));
      float panScale = std::min(1.0f, zoomBase / 0.5f);
      float dynamicPanAngle = (-average.coords[0] / pitchHalfW) * (cameraUserAngleFactor * 0.5f + 0.1f) * 0.25f * pi * 1.24f * panScale;
      float baseTiltAngle = (cameraUserAngleFactor - 0.5f) * 0.25f * pi;
      cameraNodeOrientation.SetAngleAxis(dynamicPanAngle + baseTiltAngle, Vector3(0, 0, 1));
      cameraNodePosition = average * Vector3(1.0f * (1.0f - cameraUserAngleFactor * 0.2f) * (1.0f - cameraUserZoom * 0.3f), 0.9f - cameraUserZoom * 0.3f, 0.2f) + Vector3(0, -41.4f - (cameraUserFOV * 3.7f) + pow(height, 1.2f) * 0.46f, 10.0f + height) * zoom;
      cameraFOV = (fov * 28.0f) - (cameraNodePosition.coords[1] / 30.0f);
      cameraNearCap = 1.0f;
      cameraFarCap = 200;
      Aproxima(false); Treme();

    } else if (camMethod == 2) {

      // birds-eye cam

      cameraOrientation = QUATERNION_IDENTITY;
      cameraNodeOrientation = QUATERNION_IDENTITY;
      cameraNodePosition = average * Vector3(1, 1, 0) + Vector3(0, 0, 50 + zoom * 20.0);
      cameraFOV = 28;
      cameraNearCap = 40 + height - 5;
      cameraFarCap = 250;//65 + height * 1.2; doesn't work wtf?

    } else if (camMethod == 3) {

      // tele cam

      zoom = (0.6f + zoom * 1.0f) * (1.0f / fov);

    }

  } else {

    // scorer cam

    Vector3 targetPos = ball->Predict(0).Get2D();
    if (lastGoalScorer) {
      targetPos = lastGoalScorer->GetPosition();
    }

    radian rot = (float)goalScoredTimer * 0.0005f;
    cameraOrientation.SetAngleAxis(0.45f * pi, Vector3(1, 0, 0));
    cameraNodeOrientation.SetAngleAxis(rot, Vector3(0, 0, 1));
    cameraNodePosition = targetPos + Vector3(0, -1, 0).GetRotated2D(rot) * 15.0f + Vector3(0, 0, 3);
    cameraFOV = 35.0f;

    cameraNearCap = 1;
    cameraFarCap = 220;

    if (goalScoredTimer == 6000 && !Carreira::Get().Ligada() && !std::getenv("VDC_RAPIDO")) {
      pause = true;
      sig_OnExtendedReplayMoment(this);
    }
  }
}
#endif


// THE SPICE

void Match::Get() {
}

void Match::Process() {

  unsigned long time_ms = EnvironmentManager::GetInstance().GetTime_ms() - gameSequenceInfo.startTime_ms;
  timeSincePreviousProcess_ms = time_ms - GetPreviousProcessTime_ms();
  previousProcessTime_ms = time_ms;

#ifndef GPFB_HEADLESS
  if (UserEventManager::GetInstance().GetKeyboardState(SDLK_F1)) {
    SetRandomSunParams();
    UserEventManager::GetInstance().SetKeyboardState(SDLK_F1, false);
  }
#endif

  if (gameOver) {
    if (Carreira::Get().Ligada()) {  // sem passar pelas paginas do menu antigo, que podem nao estar abertas
      if (!Carreira::Get().fimAvisado) {
        Carreira::Get().fimAvisado = true;
        float p1 = matchData->GetPossessionTime_ms(0), p2 = matchData->GetPossessionTime_ms(1), t = std::max(1.0f, p1 + p2);
        Log(e_Notice, "Match", "GameOver", "avisando o aplicativo");
        UserEventManager::GetInstance().NotifyGameOver(matchData->GetGoalCount(0), matchData->GetGoalCount(1), (int)round(p1 / t * 100.0f), (int)round(p2 / t * 100.0f), matchData->GetShots(0), matchData->GetShots(1));
      }
    } else sig_OnGameOver(this);
  }

  if (trainingManager) {
    trainingManager->Process();
  } else if (Carreira::Get().Ligada()) Carreira::Get().Passo();

  if (!pause) {

    if (IsInPlay()) {
      CheckBallCollisions(); // todo: should not read geoms during process
    }


    // HIJ IS EEN HONDELUUUL

    referee->Process();


    // ball

    previousBallPos = ball->Predict(0);
    ball->Process();
#ifndef GPFB_HEADLESS
    if (replaySozinho) bolaVista.push_back(ball->Predict(0));
#endif


    // create mental images for the AI to use

    MentalImage *mentalImage = new MentalImage(this);
    mentalImage->TakeSnapshot();
    mentalImages.insert(mentalImages.begin(), mentalImage);
    if (mentalImages.size() > 60) {
      MentalImage *mentalImageToDelete = mentalImages.back();
      mentalImages.pop_back();
      delete mentalImageToDelete;
    }


    // obvious

    if (humanoFalso) static_cast<HumanoFalso*>(humanoFalso)->Pensa();
    teams[0]->UpdateSwitch();
    teams[1]->UpdateSwitch();
    teams[0]->Process();
    teams[1]->Process();
    officials->Process();

    teams[0]->UpdatePossessionStats();
    teams[1]->UpdatePossessionStats();
    CalculateBestPossessionTeamID();

    if (GetBallRetainer() == 0) {
      signed int bestTeamID = GetBestPossessionTeamID();
      if (bestTeamID != -1) {
        Player *candidate = teams[GetBestPossessionTeamID()]->GetDesignatedTeamPossessionPlayer();
        if (candidate != GetDesignatedPossessionPlayer()) {
          unsigned int designatedTime = GetDesignatedPossessionPlayer()->GetTimeNeededToGetToBall_ms();
          unsigned int candidateTime = candidate->GetTimeNeededToGetToBall_ms();
          float timeRating = (float)(candidateTime + 10) / (float)(designatedTime + 10);
          if (timeRating < 0.85f || (GetDesignatedPossessionPlayer() == Carreira::Get().Atleta() && !Carreira::Get().VaiNaBola())) designatedPossessionPlayer = candidate;
        }
      } else {
        // just stick with current team
        designatedPossessionPlayer = teams[GetDesignatedPossessionPlayer()->GetTeamID()]->GetDesignatedTeamPossessionPlayer();
      }
    } else {
      designatedPossessionPlayer = GetBallRetainer();
    }

    //if (context->debugMode == e_DebugMode_Tactical)
    //context->largeDebugCircle->SetPosition(designatedPossessionPlayer->GetPosition());

    CheckHumanoidCollisions(); // todo: should not read geoms during process


    // crowd excitement

    if (GetBestPossessionTeamID() != -1) {
      float cur_excitement;
      if (!IsGoalScored()) {
        if (IsInPlay()) {
          float distance = (Vector3(pitchHalfW * -teams[GetBestPossessionTeamID()]->GetSide(), 0, 0) - GetPlayer(teams[GetBestPossessionTeamID()]->GetBestPossessionPlayerID())->GetPosition()).GetLength();
          distance = clamp(distance / 80.0f, 0.3f, 0.7f);
          cur_excitement = 1.0f - distance;
          cur_excitement = pow(cur_excitement, 1.2f);
        } else {
          cur_excitement = 0.2f;
        }
      } else {
        cur_excitement = 1.0f;
      }
      if (cur_excitement > excitement) {
        // fast rise
        excitement = clamp(excitement * 0.98f + cur_excitement * 0.02f, 0.0f, 1.0f);
      } else {
        // slow decay
        excitement = clamp(excitement * 0.998f + cur_excitement * 0.002f, 0.0f, 1.0f);
      }
#ifndef GPFB_HEADLESS
      crowd01->SetGain(torcida->Coro() * (excitement) * 0.5f * context->config->GetReal("audio_volume", 0.5f));
      crowd02->SetGain(torcida->Coro() * clamp((excitement - 0.3f) * 1.43f, 0.0f, 1.0f) * 0.5f * context->config->GetReal("audio_volume", 0.5f));
#endif
    }
#ifndef GPFB_HEADLESS
    if (torcida) torcida->Passo(this, excitement);
#endif


    // time

    if (IsInPlay() && !IsInSetPiece()) matchTime_ms += 10 * (1.0f / matchDurationFactor);
    actualTime_ms += 10;
    if (IsGoalScored()) goalScoredTimer += 10; else goalScoredTimer = 0;

    if (IsInPlay() && !IsInSetPiece()) GetMatchData()->AddPossessionTime_10ms(designatedPossessionPlayer->GetTeamID());


    // check for goals

    bool t1goal = CheckForGoal(teams[0]->GetSide());
    bool t2goal = CheckForGoal(teams[1]->GetSide());
    if (t1goal) ballIsInGoal = true;
    if (t2goal) ballIsInGoal = true;
    if (IsInPlay()) {
      if (t1goal) {
        matchData->SetGoalCount(teams[1]->GetID(), matchData->GetGoalCount(1) + 1);
#ifndef GPFB_HEADLESS
        scoreboard->SetGoalCount(1, matchData->GetGoalCount(1));
#endif
        goalScored = true;
        lastGoalTeamID = teams[1]->GetID();
        teams[1]->GetController()->UpdateTactics();
      }
      if (t2goal) {
        matchData->SetGoalCount(teams[0]->GetID(), matchData->GetGoalCount(0) + 1);
#ifndef GPFB_HEADLESS
        scoreboard->SetGoalCount(0, matchData->GetGoalCount(0));
#endif
        goalScored = true;
        lastGoalTeamID = teams[0]->GetID();
        teams[0]->GetController()->UpdateTactics();
      }
      if (t1goal || t2goal) {
        if (trainingManager) {
          trainingManager->OnGoalScored(t1goal ? 1 : 0);
        }

        // find out who scored
        bool ownGoal = true;
        if (GetLastTouchTeamID(e_TouchType_Intentional_Kicked) == GetLastGoalTeamID() || GetLastTouchTeamID(e_TouchType_Intentional_Nonkicked) == GetLastGoalTeamID()) ownGoal = false;

        Carreira::Get().Gol(GetLastGoalTeamID(), teams[GetLastGoalTeamID()]->GetLastTouchPlayer(), ownGoal);
        if (!ownGoal) {
          lastGoalScorer = teams[GetLastGoalTeamID()]->GetLastTouchPlayer();
          if (lastGoalScorer) {
            SpamMessage("GOL do " + matchData->GetTeamData(GetLastGoalTeamID())->GetName() + "! " + lastGoalScorer->GetPlayerData()->GetLastName() + " marcou.", 4000);
          } else {
            SpamMessage("GOOOL!", 4000);
          }
        }

        else { // own goal
          lastGoalScorer = teams[abs(GetLastGoalTeamID() - 1)]->GetLastTouchPlayer();
          if (lastGoalScorer) {
            SpamMessage("Gol contra! " + lastGoalScorer->GetPlayerData()->GetLastName() + " deu azar.", 4000);
          } else {
            SpamMessage("Gol contra!", 4000);
          }
        }

      }
    }


    // average possession side

    if (IsInPlay()) {
      if (GetBestPossessionTeamID() >= 0) {
        float sideValue = 0;
        sideValue += (GetTeam(0)->GetFadingTeamPossessionAmount() - 0.5f) * GetTeam(0)->GetSide();
        sideValue += (GetTeam(1)->GetFadingTeamPossessionAmount() - 0.5f) * GetTeam(1)->GetSide();
        possessionSideHistory->Insert(sideValue);
      }
    }


    if (GetReferee()->GetBuffer().active == true &&
        (GetReferee()->GetCurrentFoulType() == 2 || GetReferee()->GetCurrentFoulType() == 3) &&
        GetReferee()->GetBuffer().stopTime < GetActualTime_ms() - 1000) {

      if (GetReferee()->GetBuffer().prepareTime > GetActualTime_ms()) { // FOUL, film referee
#ifndef GPFB_HEADLESS
        SetAutoUpdateIngameCamera(false);
        FollowCamera(cameraOrientation, cameraNodeOrientation, cameraNodePosition, cameraFOV, officials->GetReferee()->GetPosition() + Vector3(0, 0, 0.8f), 1.5f);
        cameraNearCap = 1;
        cameraFarCap = 220;
#endif
        if (officials->GetReferee()->GetCurrentFunctionType() == e_FunctionType_Special) referee->AlterSetPiecePrepareTime(GetActualTime_ms() + 1000);
      } else { // back to normal
#ifndef GPFB_HEADLESS
        SetAutoUpdateIngameCamera(true);
#endif
      }

    }

  } // end if !pause

#ifndef GPFB_HEADLESS
  if (autoUpdateIngameCamera) UpdateIngameCamera();
#endif

  if (!pause) {
    unsigned int zoomTime = 2000;
    unsigned int startTime = 0;
    if (actualTime_ms < zoomTime + startTime) { // nice effect at the start

      Quaternion initialOrientation = QUATERNION_IDENTITY;
      initialOrientation.SetAngleAxis(0.0f * pi, Vector3(1, 0, 0));
      Quaternion zOrientation = QUATERNION_IDENTITY;
      initialOrientation = zOrientation * initialOrientation;

      Vector3 initialPosition = Vector3(0.0f, 0.0f, 60.0);

      int subTime = clamp(actualTime_ms - startTime, 0, zoomTime);
      float bias = subTime / (float)(zoomTime);
      bias *= pi;
      bias = sin(bias - 0.5f * pi) * -0.5f + 0.5f;

#ifndef GPFB_HEADLESS
      cameraOrientation = cameraOrientation.GetSlerped(bias, QUATERNION_IDENTITY);
      cameraNodeOrientation = cameraNodeOrientation.GetSlerped(bias, initialOrientation);
      cameraNodePosition = cameraNodePosition * (1.0f - bias) + initialPosition * bias;
      cameraFOV = cameraFOV * (1.0f - bias) + 40 * bias;
      cameraNearCap = cameraNearCap * (1.0f - bias) + 2.0f * bias;
#endif

    }
  } // end if !pause


  // tactics debug

#ifndef GPFB_HEADLESS
  if (tacticsDebug && actualTime_ms % 1000 == 0) {
    for (unsigned int teamID = 0; teamID < 2; teamID++) {

      const TeamTactics &tactics = matchData->GetTeamData(teamID)->GetTactics();
      const map_Properties *userMods = tactics.userProperties.GetProperties();
      map_Properties::const_iterator tacIter = userMods->begin();
      int i = 0;
      while (tacIter != userMods->end()) {
        //printf("setting tactical debug item %s (%s)\n", (*tacIter).first.c_str(), (*tacIter).second.c_str());
        float userValue = atof((*tacIter).second.c_str());
        float autoValue = 0.0f;//autoTacticsModifiers.GetReal((*tacIter).first.c_str(), 0.5f);
        //float liveValue = liveTacticsModifiers.GetReal((*tacIter).first.c_str(), 0.5f);
        //printf("%s for team %i (entry %i): %f %f %f\n", (*tacIter).first.c_str(), teamID, i, userValue, autoValue, liveValue);
        tacticsDebug->SetValue(i, 0, teamID, userValue);
        tacticsDebug->SetValue(i, 1, teamID, autoValue);
        //tacticsDebug->SetValue(i, 2, teamID, liveValue);
        tacIter++;
        i++;
      }
    }
  }
#endif


  // log

  if (!pause && _positionLogging) {
    std::string frame = "frame" + int_to_str(GetActualTime_ms() / 10) + ":\n";
    positionLogFile << frame.c_str();

    Vector3 pos = ball->Predict(0);
    std::string bla = "    ball: " + real_to_str(pos.coords[0]) + ", " + real_to_str(pos.coords[1]) + ", " + real_to_str(pos.coords[2]) + "\n";
    positionLogFile << bla.c_str();

    std::vector<Player*> playas;
    int count = 1;
    for (int teamID = 0; teamID < 2; teamID++) {
      bla = "    team" + int_to_str(teamID + 1) + ":\n";
      positionLogFile << bla.c_str();
      GetActiveTeamPlayers(teamID, playas);
      for (unsigned int i = 0; i < playas.size(); i++) {
        Vector3 pos = playas.at(i)->GetPosition();
        bla = "        player" + int_to_str(count) + ": " + real_to_str(pos.coords[0]) + ", " + real_to_str(pos.coords[1]) + ", 0\n";
        positionLogFile << bla.c_str();
        count++;
      }
      playas.clear();
    }

    positionLogFile << bla.c_str();
  }

  iterations.Lock();
  iterations.data++;
  iterations.Unlock();
}

void Match::PreparePutBuffers() {

  gameSequenceInfo = GetScheduler()->GetTaskSequenceInfo("game");
  unsigned long time_ms = EnvironmentManager::GetInstance().GetTime_ms() - gameSequenceInfo.startTime_ms;
  timeSincePreviousPreparePut_ms = time_ms - GetPreviousPreparePutTime_ms();
  previousPreparePutTime_ms = time_ms;

  // snapshot time is the time that is 'represented' by the snapshot
  unsigned long snapshotTime_ms = gameSequenceInfo.timesRan * gameSequenceInfo.sequenceTime_ms;
  //printf("%lu, %lu\n", (GetIterations() - 1) * 10, gameSequenceInfo.timesRan * gameSequenceInfo.sequenceTime_ms);
  //printf("PREP time: %lu, snapshot time: %lu, actual time: %lu\n", time_ms, snapshotTime_ms, actualTime_ms);

  if (!GetPause()) {
    ball->PreparePutBuffers(snapshotTime_ms);
    teams[0]->PreparePutBuffers(snapshotTime_ms);
    teams[1]->PreparePutBuffers(snapshotTime_ms);
    officials->PreparePutBuffers(snapshotTime_ms);
  }

#ifndef GPFB_HEADLESS
  buf_cameraOrientation.SetValue(cameraOrientation, snapshotTime_ms);
  buf_cameraNodeOrientation.SetValue(cameraNodeOrientation, snapshotTime_ms);

  // test fun!
  //float xfun = sin((float)EnvironmentManager::GetInstance().GetTime_ms() * 0.001f) * 60;
  //float xfun = sin((float)(EnvironmentManager::GetInstance().GetTime_ms() + PredictFrameTimeToGo_ms(7)) * 0.001f) * 60;
  //float xfun = sin(snapshotTime_ms * 0.001f) * 60.0f;
  //buf_cameraNodePosition.SetValue(cameraNodePosition + Vector3(xfun, 0, 0), snapshotTime_ms);
  buf_cameraNodePosition.SetValue(cameraNodePosition, snapshotTime_ms);

  //printf("timetogo prediction: %i ms\n", PredictFrameTimeToGo_ms(7));

  buf_cameraFOV.SetValue(cameraFOV, snapshotTime_ms);
  buf_cameraNearCap = cameraNearCap;
  buf_cameraFarCap = cameraFarCap;
#endif

  buf_matchTime_ms = matchTime_ms;
  buf_actualTime_ms = actualTime_ms;
}

void Match::FetchPutBuffers() {

  if (GetIterations() < 1) return; // no processes done yet

  unsigned long time_ms = EnvironmentManager::GetInstance().GetTime_ms() - gameSequenceInfo.startTime_ms;
  timeSincePreviousPut_ms = time_ms - GetPreviousPutTime_ms();
  previousPutTime_ms = time_ms;
  unsigned long putTime_ms = time_ms;// - gameSequenceInfo.startTime_ms; // test: + PredictFrameTimeToGo_ms(7) - 15;
  //printf("FETCH time: %lu - seqstarttime: %lu = put time: %lu, times ran * 10: %i\n", time_ms, gameSequenceInfo.startTime_ms, putTime_ms, (int)gameSequenceInfo.timesRan * gameSequenceInfo.sequenceTime_ms);
  //printf("FETCH buf - snapshot time delta: %i\n", (int)putTime_ms - (int)gameSequenceInfo.timesRan * gameSequenceInfo.sequenceTime_ms);
#ifndef GPFB_HEADLESS
  fetchedbuf_timeDelta = (int)putTime_ms - (int)gameSequenceInfo.timesRan * gameSequenceInfo.sequenceTime_ms;
#endif

  fetchedbuf_matchTime_ms = buf_matchTime_ms;
  fetchedbuf_actualTime_ms = buf_actualTime_ms;

#ifndef GPFB_HEADLESS
  fetchedbuf_cameraOrientation = buf_cameraOrientation.GetValue(putTime_ms);
  fetchedbuf_cameraNodeOrientation = buf_cameraNodeOrientation.GetValue(putTime_ms);
  fetchedbuf_cameraNodePosition = buf_cameraNodePosition.GetValue(putTime_ms);
  fetchedbuf_cameraFOV = buf_cameraFOV.GetValue(putTime_ms);
  fetchedbuf_cameraNearCap = buf_cameraNearCap;
  fetchedbuf_cameraFarCap = buf_cameraFarCap;
#endif

  if (!GetPause()) {
    ball->FetchPutBuffers(putTime_ms);
    teams[0]->FetchPutBuffers(putTime_ms);
    teams[1]->FetchPutBuffers(putTime_ms);
    officials->FetchPutBuffers(putTime_ms);
  }
}

void Match::CriaMarcas() {
#ifndef GPFB_HEADLESS
  if (!Carreira::Get().Ligada()) return;
  Material mt; mt.shininess = 0.1f; mt.specular_amount = 0.0f; mt.self_illumination = Vector3(1.0f, 0, 0);
  mt.diffuseTexture = ResourceManagerPool::GetInstance().GetManager<Surface>(e_ResourceType_Surface)->Fetch("media/objects/helpers/yellow.png", true, true);
  const int E = GetTriangleMeshElementCount(), L = 28;
  auto malha = [&](const std::string &nome, const std::vector<Vector3> &v, const std::vector<Vector3> &nn, const std::vector<unsigned int> &id) {
    int n = v.size(); float *o = new float[n * 3 * E]; memset(o, 0, sizeof(float) * n * 3 * E);
    for (int i = 0; i < n; i++) for (int j = 0; j < 3; j++) { o[i * 3 + j] = v[i].coords[j]; o[(n + i) * 3 + j] = nn[i].coords[j]; o[(2 * n + i) * 3 + j] = j < 2 ? 0.5f : 0.0f; o[(3 * n + i) * 3 + j] = j == 0; o[(4 * n + i) * 3 + j] = j == 1; }
    boost::intrusive_ptr < Resource<GeometryData> > d(new Resource<GeometryData>(nome)); d->GetResource()->AddTriangleMesh(mt, o, n * 3 * E, id);
    boost::intrusive_ptr<Geometry> g = boost::static_pointer_cast<Geometry>(ObjectFactory::GetInstance().CreateObject(nome, e_ObjectType_Geometry));
    context->scene3D->CreateSystemObjects(g); g->SetGeometryData(d); g->SetLocalMode(e_LocalMode_Absolute); GetDynamicNode()->AddObject(g); g->SetPosition(Vector3(0, 0, -50), false); return g;
  };
  std::vector<Vector3> v, n; std::vector<unsigned int> id;
  for (int i = 0; i < L; i++) { float a = 2 * pi * i / L; Vector3 d(cos(a), sin(a), 0); v.push_back(d * 0.62f); v.push_back(d * 0.80f); n.push_back(Vector3(0, 0, 1)); n.push_back(Vector3(0, 0, 1)); unsigned int p = i * 2, q = ((i + 1) % L) * 2; unsigned int t[] = { p, p + 1, q + 1, p, q + 1, q }; id.insert(id.end(), t, t + 6); }
  anelEu = malha("anel_eu", v, n, id);
  v.clear(); n.clear(); id.clear();
  const int K = 4; v.push_back(Vector3(0, 0, 0)); n.push_back(Vector3(0, 0, -1)); v.push_back(Vector3(0, 0, 0.34f)); n.push_back(Vector3(0, 0, 1));
  for (int i = 0; i < K; i++) { float a = 2 * pi * i / K; v.push_back(Vector3(cos(a) * 0.17f, sin(a) * 0.17f, 0.34f)); n.push_back(Vector3(cos(a), sin(a), 0)); }
  for (int i = 0; i < K; i++) { unsigned int p = 2 + i, q = 2 + (i + 1) % K; unsigned int t[] = { 0, q, p, 1, p, q }; id.insert(id.end(), t, t + 6); }
  setaEu = malha("seta_eu", v, n, id);
#endif
}

void Match::PoeMarcas() {
#ifndef GPFB_HEADLESS
  if (!anelEu || !setaEu) return;
  if (replayEm_ms > 0) { anelEu->SetPosition(Vector3(0, 0, -50), false); setaEu->SetPosition(Vector3(0, 0, -50), false); return; }
  Player *eu = Carreira::Get().Atleta(); bool sim = Carreira::Get().Preso() && eu;
  Vector3 p = sim ? eu->GetGeomPosition().Get2D() : Vector3(0, 0, -50);
  anelEu->SetPosition(p + Vector3(0, 0, 0.03f), false);
  setaEu->SetPosition(p + Vector3(0, 0, 1.98f + 0.04f * sin(fetchedbuf_actualTime_ms * 0.006f)), false);
#endif
}

void Match::Put() {
#ifndef GPFB_HEADLESS
#endif

  if (GetIterations() < 2) return; // no processes done yet (todo: this is not the correct way to measure that :p)

  // fun!
  //sunNode->SetPosition(Vector3(sin(buf_actualTime_ms * 0.001) * 3000, cos(buf_actualTime_ms * 0.001) * 3000, 1000.0));

/*
  unsigned long time_ms = EnvironmentManager::GetInstance().GetTime_ms();
  timeSincePreviousPut_ms = time_ms - GetPreviousPutTime_ms();
  previousPutTime_ms = time_ms;
  unsigned long putTime_ms = time_ms - gameSequenceInfo.startTime_ms; // test: + PredictFrameTimeToGo_ms(7) - 15;
  //printf("PUT time: %lu - seqstarttime: %lu = put time: %lu, times ran * 10: %i\n", time_ms, gameSequenceInfo.startTime_ms, putTime_ms, (int)gameSequenceInfo.timesRan * gameSequenceInfo.sequenceTime_ms);
  //printf("PUT put - snapshot time delta: %i\n", (int)putTime_ms - (int)gameSequenceInfo.timesRan * gameSequenceInfo.sequenceTime_ms);
*/

#ifndef GPFB_HEADLESS
  camera->SetPosition(Vector3(0, 0, 0), false);
  camera->SetRotation(fetchedbuf_cameraOrientation, false);
  cameraNode->SetPosition(fetchedbuf_cameraNodePosition, false);
/*
  int targetTime = EnvironmentManager::GetInstance().GetTime_ms() - 10;
  float bias = NormalizedClamp(targetTime, buf_testTime[0], buf_testTime[1] + 1);
  //printf("%i (%i - %i)\n", targetTime, buf_testTime[0], buf_testTime[1]);

  unsigned long time_ms = EnvironmentManager::GetInstance().GetTime_ms();
  int diff = buf_testTime[1] - buf_testTime[0];
  printf("%i to %i (%i)\n", buf_testTime[0] - time_ms, buf_testTime[1] - time_ms, diff);

  //printf("%f\n", bias);
  Vector3 resultPos = buf_testPos[0] * (1.0f - bias) + buf_testPos[1] * bias;
  cameraNode->SetPosition(resultPos, false);
*/

  cameraNode->SetRotation(fetchedbuf_cameraNodeOrientation, false);
  camera->SetFOV(fetchedbuf_cameraFOV);
  camera->SetCapping(fetchedbuf_cameraNearCap, g_campo.cenario ? std::max(fetchedbuf_cameraFarCap, 580.0f) : fetchedbuf_cameraFarCap);
#endif

  if (!GetPause()) {

#ifndef GPFB_HEADLESS
    if (context->debugMode == e_DebugMode_AI) {
      int contextW, contextH, bpp; // context
      GetContext()->scene2D->GetContextSize(contextW, contextH, bpp);
      //fade out effect
      GetDebugOverlay()->SetAlpha(0.5f);
    }
#endif

/*
    // side view hack
    Quaternion rot;
    rot.SetAngleAxis(pi * 0.5, Vector3(1, 0, 0));
    camera->SetPosition(Vector3(0, 0, 0), false);
    camera->SetRotation(rot, false);
    cameraNode->SetRotation(QUATERNION_IDENTITY, false);
    cameraNode->SetPosition(Vector3(0, -60, 1), false);
    camera->SetFOV(2);
*/

    ball->Put();
    teams[0]->Put();
    teams[1]->Put();
    officials->Put();
    PoeMarcas();
#ifndef GPFB_HEADLESS
    treinoCampo.Quadro(ball->GetBallGeom()->GetDerivedPosition(), Carreira::Get().Atleta() ? Carreira::Get().Atleta()->GetGeomPosition() : Vector3(0, 0, -50), fetchedbuf_actualTime_ms);
#endif

  } else { // pause
#ifndef GPFB_HEADLESS
    ProcessReplayMessages();
#endif
  }

  GetDynamicNode()->RecursiveUpdateSpatialData(e_SpatialDataType_Both);
#ifndef GPFB_HEADLESS
  cenario.Olha(camera->GetDerivedPosition());
  { Vector3 p = camera->GetDerivedPosition(); Quaternion r = camera->GetDerivedRotation(); float f = camera->GetFOV(); boost::mutex::scoped_lock l(travaTela); telaPos = p; telaRot = r; telaFov = f; }
#endif

  if (!pause) {

    if (replayEm_ms > 0) { teams[0]->Hide2D(); teams[1]->Hide2D(); } else { teams[0]->Put2D(); teams[1]->Put2D(); }

    //if (buf_actualTime_ms % 100 == 0) { // a better way would be to count iterations (this modulo is irregular since not all process runs are put)
      // clock

      int seconds = (int)(fetchedbuf_matchTime_ms / 1000.0) % 60;
      int minutes = (int)(fetchedbuf_matchTime_ms / 60000.0);

      std::string timeStr = "";
      if (minutes < 10) timeStr += "0";
      timeStr += int_to_str(minutes);
      timeStr += ":";
      if (seconds < 10) timeStr += "0";
      timeStr += int_to_str(seconds);
#ifndef GPFB_HEADLESS
      scoreboard->SetTimeStr(timeStr);
#ifdef __ANDROID__
      static std::string lastAndroidTelemetryTime = "";
      if (timeStr != lastAndroidTelemetryTime) {
        lastAndroidTelemetryTime = timeStr;
        std::string t1Name = matchData->GetTeamData(0)->GetShortName();
        std::string t2Name = matchData->GetTeamData(1)->GetShortName();
        int t1Score = matchData->GetGoalCount(0);
        int t2Score = matchData->GetGoalCount(1);
        blunted::UserEventManager::GetInstance().UpdateMatchTelemetry(t1Name, t2Name, t1Score, t2Score, timeStr);
      }
#endif
    //}

    if (messageCaptionRemoveTime_ms <= fetchedbuf_actualTime_ms) messageCaption->Hide();

    if (perfCaption && fetchedbuf_actualTime_ms > lastPerfUpdateTime_ms + 250) {
      lastPerfUpdateTime_ms = fetchedbuf_actualTime_ms;
      perfCaption->SetCaption(PerformanceProfiler::GetInstance().GetHudString());
      int colorType = PerformanceProfiler::GetInstance().GetHudColorType();
      if (colorType == 0) perfCaption->SetColor(Vector3(50, 255, 50));
      else if (colorType == 1) perfCaption->SetColor(Vector3(255, 230, 50));
      else perfCaption->SetColor(Vector3(255, 50, 50));
    }


    // radar

    radar->Put();


    if (tacticsDebug) {
      tacticsDebug->Redraw();
    }
#endif


    // replay
#ifndef GPFB_HEADLESS
    CaptureReplayFrame(fetchedbuf_actualTime_ms + fetchedbuf_timeDelta);
    { const long quando = replayEm_ms; if (quando > 0) AplicaReplay(quando); }   // so por cima do que foi desenhado: o proximo quadro parte outra vez das posicoes do jogo
    UpdateGoalNetting(GetBall()->BallTouchesNet());

    if (context->debugMode == e_DebugMode_AI) GetDebugOverlay()->OnChange();
#endif

  } else {
    teams[0]->Hide2D();
    teams[1]->Hide2D();
  }

}

boost::intrusive_ptr<Node> Match::GetDynamicNode() {
  return dynamicNode;
}

#ifndef GPFB_HEADLESS
// O mesmo que ApplyReplayFrame, com uma busca so para todas as pecas: no replay automatico isso roda a cada quadro
void Match::AplicaReplay(unsigned long quando) {
  if (replay.empty() || replay.front()->frames.size() < 2) return; const boost::circular_buffer<ReplaySpatialFrame> &f = replay.front()->frames;
  size_t a = 0, b = f.size() - 1; if (f[a].frameTime_ms > quando) return; while (b - a > 1) { const size_t m = (a + b) / 2; if (f[m].frameTime_ms <= quando) a = m; else b = m; }
  const float dt = std::max(1.0f, (float)f[b].frameTime_ms - (float)f[a].frameTime_ms), k = clamp(((float)quando - (float)f[a].frameTime_ms) / dt, 0.0f, 1.0f);
  for (ReplaySpatial *r : replay) { if (r->frames.size() != f.size()) continue; const ReplaySpatialFrame &x = r->frames[a], &y = r->frames[b]; r->spatial->SetPosition(x.position * (1 - k) + y.position * k, false); r->spatial->SetRotation(x.orientation.GetSlerped(k, y.orientation).GetNormalized(), false); }
  GetDynamicNode()->RecursiveUpdateSpatialData(e_SpatialDataType_Both);
  std::vector<Player*> l; GetActiveTeamPlayers(0, l); GetActiveTeamPlayers(1, l); for (Player *p : l) { p->GetHumanoidNode()->RecursiveUpdateSpatialData(e_SpatialDataType_Both); p->UpdateFullbodyNodes(); }   // o esqueleto nao mora no no do campo: precisa ser refeito a parte
  std::vector<PlayerBase*> o; GetOfficialPlayers(o); for (PlayerBase *p : o) { p->GetHumanoidNode()->RecursiveUpdateSpatialData(e_SpatialDataType_Both); p->UpdateFullbodyNodes(); }
}

void Match::ApplyReplayFrame(unsigned long replayTime_ms) {

  for (unsigned int i = 0; i < replay.size(); i++) {

    /* todo: smoothing
    std::map<unsigned long, ReplayFrame>::iterator iter1 = replay.at(i).frames.find(first_ms);
    if (iter1 == replay.at(i).frames.end()) printf("FRAME NOT FOUND, SHOULD NOT HAPPEN AAARGHH\n");
    std::map<unsigned long, ReplayFrame>::iterator iter2 = replay.at(i).frames.find(last_ms);
    if (iter2 == replay.at(i).frames.end()) printf("FRAME NOT FOUND, SHOULD NOT HAPPEN AAARGHH\n");
    */

    boost::circular_buffer<ReplaySpatialFrame>::iterator iter = replay.at(i)->frames.begin();
    while (iter != replay.at(i)->frames.end()) {
      if (iter->frameTime_ms >= replayTime_ms) {
        boost::circular_buffer<ReplaySpatialFrame>::iterator iterPrev = iter;
        if (iterPrev != replay.at(i)->frames.begin()) iterPrev--;
        const ReplaySpatialFrame &frame1 = *iterPrev;//->frames.at(frame - 1);
        const ReplaySpatialFrame &frame2 = *iter;//->frames.at(frame);
        int count = frame2.frameTime_ms - frame1.frameTime_ms;
        int offset = replayTime_ms - frame1.frameTime_ms;
        if (count == 0) count = 1; // never divide by zero, will implode universe
        float bias = (float)offset / (float)count;
        //printf("bias: %f\n", bias);

        replay.at(i)->spatial->SetPosition(frame1.position * (1.0f - bias) + frame2.position * bias, false);
        //frame1.orientation.MakeSameNeighborhood(frame2.orientation); only needed for Lerp
        replay.at(i)->spatial->SetRotation(frame1.orientation.GetSlerped(bias, frame2.orientation).GetNormalized(), false);
        replay.at(i)->spatial->RecursiveUpdateSpatialData(e_SpatialDataType_Both);
        break;
      }
      iter++;
    }

  }

  std::vector<Player*> players;
  GetActiveTeamPlayers(0, players);
  GetActiveTeamPlayers(1, players);
  for (unsigned int i = 0; i < players.size(); i++) {
    players.at(i)->UpdateFullbodyNodes();
  }
  std::vector<PlayerBase*> playerOfficials;
  GetOfficialPlayers(playerOfficials);
  for (unsigned int i = 0; i < playerOfficials.size(); i++) {
    playerOfficials.at(i)->UpdateFullbodyNodes();
  }

  boost::circular_buffer<ReplayBallTouchesNetFrame>::iterator iter = replayBallTouchesNetFrames.begin();
  while (iter != replayBallTouchesNetFrames.end()) {
    if (iter->frameTime_ms >= replayTime_ms) {
      bool ballTouchesNet = (*iter).ballTouchesNet;
      UpdateGoalNetting(ballTouchesNet);
      break;
    }
    iter++;
  }
}

void Match::GetReplaySpatials(std::list < boost::intrusive_ptr<Spatial> > &spatials) {

  spatials.push_back(teams[0]->GetSceneNode());
  teams[0]->GetSceneNode()->GetSpatials(spatials);
  spatials.push_back(teams[1]->GetSceneNode());
  teams[1]->GetSceneNode()->GetSpatials(spatials);
  spatials.push_back(ball->GetBallGeom());
  spatials.push_back(context->greenPilon);
  spatials.push_back(context->bluePilon);
  spatials.push_back(context->yellowPilon);
  spatials.push_back(context->redPilon);
  spatials.push_back(context->smallDebugCircle1);
  spatials.push_back(context->smallDebugCircle2);
  spatials.push_back(context->largeDebugCircle);
  spatials.push_back(officials->GetYellowCardGeom());
  spatials.push_back(officials->GetRedCardGeom());

  std::vector<Player*> players;
  GetActiveTeamPlayers(0, players);
  GetActiveTeamPlayers(1, players);
  for (unsigned int i = 0; i < players.size(); i++) {
    spatials.push_back(players.at(i)->GetHumanoidNode());
    players.at(i)->GetHumanoidNode()->GetSpatials(spatials);
  }
  std::vector<PlayerBase*> playerOfficials;
  GetOfficialPlayers(playerOfficials);
  for (unsigned int i = 0; i < playerOfficials.size(); i++) {
    spatials.push_back(playerOfficials.at(i)->GetHumanoidNode());
    playerOfficials.at(i)->GetHumanoidNode()->GetSpatials(spatials);
  }

}

void Match::CaptureReplayFrame(unsigned long replayTime_ms) {
  for (unsigned int i = 0; i < replay.size(); i++) {

    Vector3 pos = replay.at(i)->spatial->GetPosition();
    Quaternion orient = replay.at(i)->spatial->GetRotation();

    ReplaySpatialFrame frame;
    frame.frameTime_ms = replayTime_ms;
    frame.position = pos;
    frame.orientation = orient;
    replay.at(i)->frames.push_back(frame);

  }

  ReplayBallTouchesNetFrame ballTouchesNetFrame;
  ballTouchesNetFrame.frameTime_ms = replayTime_ms;
  ballTouchesNetFrame.ballTouchesNet = GetBall()->BallTouchesNet();
  replayBallTouchesNetFrames.push_back(ballTouchesNetFrame);
}
#endif

bool Match::CheckForGoal(signed int side) {
  if (fabs(ball->Predict(10).coords[0]) < pitchHalfW - 1.0) return false;

  Line line;
  line.SetVertex(0, previousBallPos);
  line.SetVertex(1, ball->Predict(0));

  Triangle goal1;
  goal1.SetVertex(0, Vector3((pitchHalfW + lineHalfW + 0.11f) * side, 3.7f, 0));
  goal1.SetVertex(1, Vector3((pitchHalfW + lineHalfW + 0.11f) * side, -3.7f, 0));
  goal1.SetVertex(2, Vector3((pitchHalfW + lineHalfW + 0.11f) * side, 3.7f, 2.5f));
  goal1.SetNormals(Vector3(-side, 0, 0));
  Triangle goal2;
  goal2.SetVertex(0, Vector3((pitchHalfW + lineHalfW + 0.11f) * side, -3.7f, 0));
  goal2.SetVertex(1, Vector3((pitchHalfW + lineHalfW + 0.11f) * side, -3.7f, 2.5f));
  goal2.SetVertex(2, Vector3((pitchHalfW + lineHalfW + 0.11f) * side, 3.7f, 2.5f));
  goal2.SetNormals(Vector3(-side, 0, 0));

  //match->SetDebugPilon(Vector3(55 * side, 3.66, 2.44));
  //match->SetDebugPilon2(line.GetVertex(1));

  Vector3 intersectVec;
  bool intersect = goal1.IntersectsLine(line, intersectVec);
  if (!intersect) {
    intersect = goal2.IntersectsLine(line, intersectVec);
  }

  // extra check: ball could have gone 'in' via the side netting, if line begin == inside pitch, but outside of post, and line end == in goal. disallow!
  if (fabs(previousBallPos.coords[1]) > 3.7 && fabs(previousBallPos.coords[0]) > pitchHalfW - lineHalfW - 0.11) return false;

  if (intersect) return true; else return false;
}

void Match::CalculateBestPossessionTeamID() {
  if (GetBallRetainer() != 0) {
    int retainTeamID = GetBallRetainer()->GetTeamID();
    bestPossessionTeamID = retainTeamID;
  } else {
    int bestTime_ms[2] = { 100000, 100000 };
    for (int teamID = 0; teamID < 2; teamID++) {
      bestTime_ms[teamID] = teams[teamID]->GetTimeNeededToGetToBall_ms();
    }

    if (bestTime_ms[0] < bestTime_ms[1]) bestPossessionTeamID = 0;
    else if (bestTime_ms[0] > bestTime_ms[1]) bestPossessionTeamID = 1;
    else if (bestTime_ms[0] == bestTime_ms[1]) bestPossessionTeamID = -1;
  }
}

void Match::CheckHumanoidCollisions() {
  std::vector<Player*> players;

  GetTeam(0)->GetActivePlayers(players);
  GetTeam(1)->GetActivePlayers(players);

  // outer vectors index == players[] index
  std::vector < std::vector<PlayerBounce> > playerBounces;

  // insert an empty entry for every player
  for (unsigned int i1 = 0; i1 < players.size(); i1++) {
    std::vector<PlayerBounce> bounce;
    playerBounces.push_back(bounce);
  }

  // check each combination of humanoids once
  for (unsigned int i1 = 0; i1 < players.size() - 1; i1++) {
    for (unsigned int i2 = i1 + 1; i2 < players.size(); i2++) {
      Vector3 tripVec1, tripVec2;
      CheckHumanoidCollision(players.at(i1), players.at(i2), playerBounces.at(i1), playerBounces.at(i2));
    }
  }

  // do bouncy magic
  for (unsigned int i1 = 0; i1 < players.size(); i1++) {

    float totalForce = 0.0f;

    //if (playerBounces.at(i1).size() > 0) printf("  player %i.. ", players.at(i1)->GetID());

    for (unsigned int i2 = 0; i2 < playerBounces.at(i1).size(); i2++) {

      const PlayerBounce &bounce = playerBounces.at(i1).at(i2);
      totalForce += bounce.force;

    }

    if (totalForce > 0.0f) {

      //if (playerBounces.at(i1).size() > 0) printf("%f, %f; ", totalBias, multiplier);

      Vector3 bounceVec;
      for (unsigned int i2 = 0; i2 < playerBounces.at(i1).size(); i2++) {

        const PlayerBounce &bounce = playerBounces.at(i1).at(i2);
        bounceVec += (bounce.opp->GetMovement() - players.at(i1)->GetMovement()) * bounce.force * (bounce.force / totalForce);

        // //SetGreenDebugPilon(bounce.opp->GetPosition() + bounce.opp->GetMovement());
        // if (players.at(i1)->GetTeamID() == 0) {
        //   SetRedDebugPilon(players.at(i1)->GetPosition() + players.at(i1)->GetMovement());
        // } else {
        //   SetGreenDebugPilon(players.at(i1)->GetPosition() + players.at(i1)->GetMovement());
        // }

      }

      //if (playerBounces.at(i1).size() > 0) printf("\n");
      // okay, accumulated all, now distribute them in normalized fashion
      players.at(i1)->OffsetPosition(bounceVec * 0.01f * 1.0f);
      //printf("moving player %i\n", i1);
    }

  }

}

void Match::CheckHumanoidCollision(Player *p1, Player *p2, std::vector<PlayerBounce> &p1Bounce, std::vector<PlayerBounce> &p2Bounce) {
  float distanceFactor = 0.72f;
  float bouncePlayerRadius = 0.5f * distanceFactor;
  float similarPlayerRadius = 0.8f * distanceFactor;
  float similarExp = 0.2f;//0.8f;
  float similarForceFactor = 0.25f; // 0.5f would be the full effect

  Vector3 p1pos = p1->GetPosition();
  Vector3 p2pos = p2->GetPosition();

  float distance = (p1pos - p2pos).GetLength();

  Vector3 p1movement = p1->GetMovement();
  Vector3 p2movement = p2->GetMovement();
  assert(p1movement.coords[2] == 0.0f);
  assert(p2movement.coords[2] == 0.0f);

  float bounceBias = 0.0f;
  Vector3 bounceVec;
  float p1backFacing = 0.5f;
  float p2backFacing = 0.5f;

  if (distance < bouncePlayerRadius * 2.0f ||
      distance < (bouncePlayerRadius + similarPlayerRadius) * 2.0f) {

    bounceVec = (p1pos - p2pos).GetNormalized(Vector3(0, -1, 0));

/*
    // skew a bit so the bounce is mostly sideways from possession player - this way, players are more likely to walk side by side in ball battles instead of behind each other
    if (p1 == GetDesignatedPossessionPlayer() || p2 == GetDesignatedPossessionPlayer()) {
      //radian angle = GetDesignatedPossessionPlayer()->GetDirectionVec().GetAngle2D();
      radian angle = GetBall()->GetMovement().Get2D().GetNormalized(GetDesignatedPossessionPlayer()->GetDirectionVec()).GetAngle2D();
      bounceVec.Rotate2D(-angle);
      bounceVec.coords[0] *= 0.5f;
      bounceVec.Rotate2D(angle);
      bounceVec.Normalize();
    }
*/

    // back facing
    Vector3 p1facing = p1->GetDirectionVec().GetRotated2D(p1->GetRelBodyAngle() * 0.7f);
    Vector3 p2facing = p2->GetDirectionVec().GetRotated2D(p2->GetRelBodyAngle() * 0.7f);
    p1backFacing = clamp(p1facing.GetDotProduct( bounceVec) * 0.5f + 0.5f, 0.0f, 1.0f); // 0 .. 1 == worst .. best
    p2backFacing = clamp(p2facing.GetDotProduct(-bounceVec) * 0.5f + 0.5f, 0.0f, 1.0f);

    if (distance < bouncePlayerRadius * 2.0f) {

      bounceBias += p1backFacing * 0.8f;
      bounceBias -= p2backFacing * 0.8f;

      // velocity, faster is worse
      float p1velocity = p1->GetFloatVelocity();
      float p2velocity = p2->GetFloatVelocity();
      bounceBias -= clamp(((p1velocity - p2velocity) / sprintVelocity) * 0.2f, -0.2f, 0.2f);

      if (p1->TouchPending() && p1->GetCurrentFunctionType() == e_FunctionType_Interfere) bounceBias += 0.1f + 0.4f * p1->GetStat("technical_standingtackle");
      if (p1->TouchPending() && p1->GetCurrentFunctionType() == e_FunctionType_Sliding)   bounceBias += 0.1f + 0.4f * p1->GetStat("technical_slidingtackle");
      if (p2->TouchPending() && p2->GetCurrentFunctionType() == e_FunctionType_Interfere) bounceBias -= 0.1f + 0.4f * p2->GetStat("technical_standingtackle");
      if (p2->TouchPending() && p2->GetCurrentFunctionType() == e_FunctionType_Sliding)   bounceBias -= 0.1f + 0.4f * p2->GetStat("technical_slidingtackle");

      // problem is, once possession is lost (usually directly after ball is touched), bias may turn around the other way. (well, maybe that's not a problem. dunno.)
      // if (p1->HasPossession() == true) bounceBias -= 0.3f;
      // if (p2->HasPossession() == true) bounceBias += 0.3f;

      if (p1 == GetDesignatedPossessionPlayer()) bounceBias += 0.4f;
      if (p2 == GetDesignatedPossessionPlayer()) bounceBias -= 0.4f;

      // closest to ball
      if (p1 == p1->GetTeam()->GetDesignatedTeamPossessionPlayer() &&
          p2 == p2->GetTeam()->GetDesignatedTeamPossessionPlayer()) {
        float p1BallDistance = (GetBall()->Predict(10).Get2D() - p1->GetPosition()).GetLength();
        float p2BallDistance = (GetBall()->Predict(10).Get2D() - p2->GetPosition()).GetLength();
        float ballDistanceDiffFactor = clamp(std::min(p2BallDistance, 1.2f) - std::min(p1BallDistance, 1.2f), -0.6f, 0.6f) * 1.0f; // std::min is cap so difference won't matter if ball is far away (so only used in battles about the ball)
        bounceBias += ballDistanceDiffFactor;
      }

      bounceBias += p1->GetStat("physical_balance") * 1.0f;
      bounceBias -= p2->GetStat("physical_balance") * 1.0f;

      bounceBias = clamp(bounceBias, -1.0f, 1.0f);
      bounceBias *= 0.5f;

      // convert bounceBias to 0 .. 1 instead of -1 .. 1
      float bounceBias0to1 = bounceBias * 0.5f + 0.5f;
      //bounceBias0to1 = curve(bounceBias0to1, 0.5f); // more binary

      Vector3 offset1 = (p1pos - p2pos).GetNormalized(0) * (bouncePlayerRadius - distance * 0.5f) * (1.0f - bounceBias0to1) * 2.0f;
      Vector3 offset2 = (p2pos - p1pos).GetNormalized(0) * (bouncePlayerRadius - distance * 0.5f) * bounceBias0to1 * 2.0f;

      // slow down on contact
      /*
      Vector3 averageMomentum = (p1movement + p2movement) * 0.5f;
      offset1 -= averageMomentum * 0.001f;
      offset2 -= averageMomentum * 0.001f;
      */

      // make players snap to the side of opponents (rather, just a bit in front of them too)
      // todo: make less binary, and more based on stats. maybe make this whole push/pull thing a separate system?

      if (GetDesignatedPossessionPlayer() == p2 && p2->HasPossession()) {
        Vector3 p2_leftside = p2pos + p2->GetDirectionVec().GetRotated2D(0.3f * pi) * bouncePlayerRadius * 2;
        Vector3 p2_rightside = p2pos + p2->GetDirectionVec().GetRotated2D(-0.3f * pi) * bouncePlayerRadius * 2;
        float p1_to_p2_left = (p1pos - p2_leftside).GetLength();
        float p1_to_p2_right = (p1pos - p2_rightside).GetLength();
        Vector3 p2side = p1_to_p2_left < p1_to_p2_right ? p2_leftside : p2_rightside;
        // SetYellowDebugPilon(p2side);
        offset1 += (p2side - p1pos).GetNormalizedMax(0.01f) * p1->GetStat("physical_balance") * 0.3f;
      }

      else if (GetDesignatedPossessionPlayer() == p1 && p1->HasPossession()) {
        Vector3 p1_leftside = p1pos + p1->GetDirectionVec().GetRotated2D(0.3f * pi) * bouncePlayerRadius * 2;
        Vector3 p1_rightside = p1pos + p1->GetDirectionVec().GetRotated2D(-0.3f * pi) * bouncePlayerRadius * 2;
        float p2_to_p1_left = (p2pos - p1_leftside).GetLength();
        float p2_to_p1_right = (p2pos - p1_rightside).GetLength();
        Vector3 p1side = p2_to_p1_left < p2_to_p1_right ? p1_leftside : p1_rightside;
        // SetRedDebugPilon(p1side);
        offset2 += (p1side - p2pos).GetNormalizedMax(0.01f) * p2->GetStat("physical_balance") * 0.3f;
      }

      // can not bump faster than sprint
      offset1.NormalizeMax(sprintVelocity * 0.01f);
      offset2.NormalizeMax(sprintVelocity * 0.01f);


      p1->OffsetPosition(offset1);
      p2->OffsetPosition(offset2);
    }


    // take over each others movement a bit (precalc phase)

    float similarBias = 0.0f;

    if (similarForceFactor > 0.0f && distance < (bouncePlayerRadius + similarPlayerRadius) * 2.0f) {
      float shellDistance = std::max(0.0f, distance - bouncePlayerRadius * 2.0f);

      bool verbose = false;
      if ((p1->GetDebug() || p2->GetDebug()) && verbose) printf("similarbias: ");

      similarBias += p1backFacing * 0.8f;
      similarBias -= p2backFacing * 0.8f;

      // velocity, faster is worse
      float p1velocity = p1->GetFloatVelocity();
      float p2velocity = p2->GetFloatVelocity();
      similarBias -= clamp(((p1velocity - p2velocity) / sprintVelocity) * 0.2f, -0.2f, 0.2f);

      if ((p1->GetDebug() || p2->GetDebug()) && verbose) printf("backfacing: %f; ", similarBias);

      if (p1 == GetDesignatedPossessionPlayer()) similarBias += 0.6f;
      if (p2 == GetDesignatedPossessionPlayer()) similarBias -= 0.6f;

      if ((p1->GetDebug() || p2->GetDebug()) && verbose) printf("designated: %f; ", similarBias);

      // closest to ball
      if (p1 == p1->GetTeam()->GetDesignatedTeamPossessionPlayer() &&
          p2 == p2->GetTeam()->GetDesignatedTeamPossessionPlayer()) {
        float p1BallDistance = (GetBall()->Predict(10).Get2D() - p1->GetPosition()).GetLength();
        float p2BallDistance = (GetBall()->Predict(10).Get2D() - p2->GetPosition()).GetLength();
        float ballDistanceDiffFactor = clamp(std::min(p2BallDistance, 1.2f) - std::min(p1BallDistance, 1.2f), -0.6f, 0.6f) * 1.0f; // std::min is cap so difference won't matter if ball is far away (so only used in battles about the ball)
        similarBias += ballDistanceDiffFactor;
      }

      if ((p1->GetDebug() || p2->GetDebug()) && verbose) printf("ball closeness: %f; ", similarBias);

      similarBias += p1->GetStat("physical_balance") * 1.0f;
      similarBias -= p2->GetStat("physical_balance") * 1.0f;

      if ((p1->GetDebug() || p2->GetDebug()) && verbose) printf("balance stat: %f; ", similarBias);

      similarBias = clamp(similarBias, -1.0f, 1.0f);
      similarBias *= 0.9f;

      if ((p1->GetDebug() || p2->GetDebug()) && verbose) printf("result: %f\n", similarBias);

      float similarForce = clamp(1.0f - (shellDistance / (similarPlayerRadius * 2.0f)), 0.0f, 1.0f);
      similarForce = pow(similarForce, similarExp);
      similarForce *= similarForceFactor;

      assert(similarForce >= 0.0f && similarForce <= 1.0f);

      float similarBias0to1 = similarBias * 0.5f + 0.5f;


      PlayerBounce player1Bounce;
      player1Bounce.opp = p2;
      player1Bounce.force = similarForce * (1.0f - similarBias0to1);
      p1Bounce.push_back(player1Bounce);

      PlayerBounce player2Bounce;
      player2Bounce.opp = p1;
      player2Bounce.force = similarForce * similarBias0to1;
      p2Bounce.push_back(player2Bounce);
    }


    // u b trippin?

    if (distance < bouncePlayerRadius * 2.0f) {

      bool verbose = false;
      if ((p1->GetDebug() || p2->GetDebug()) && verbose) printf("trip sensitivity: ");

      float p1sensitivity = 0.0f;
      float p2sensitivity = 0.0f;

      p1sensitivity += (1.0f - p1backFacing) * 1.0f;
      p2sensitivity += (1.0f - p2backFacing) * 1.0f;

      if ((p1->GetDebug() || p2->GetDebug()) && verbose) printf("backfacing: %f - %f; ", p1sensitivity, p2sensitivity);

      // velocity, faster is worse
      float p1velocity = p1->GetFloatVelocity();
      float p2velocity = p2->GetFloatVelocity();
      p1sensitivity += NormalizedClamp(p1velocity, idleVelocity, sprintVelocity) * 1.0f;
      p2sensitivity += NormalizedClamp(p2velocity, idleVelocity, sprintVelocity) * 1.0f;

      if ((p1->GetDebug() || p2->GetDebug()) && verbose) printf("velocity: %f - %f; ", p1sensitivity, p2sensitivity);

      if (p1->HasBestPossession() == true) p1sensitivity += 1.0f;
      if (p2->HasBestPossession() == true) p2sensitivity += 1.0f;

      if ((p1->GetDebug() || p2->GetDebug()) && verbose) printf("haspossession: %f - %f; ", p1sensitivity, p2sensitivity);

      float balanceWeight = 3.0f;
      p1sensitivity += (1.0f - p1->GetStat("physical_balance") * 1.0f) * balanceWeight;
      p2sensitivity += (1.0f - p2->GetStat("physical_balance") * 1.0f) * balanceWeight;

      if ((p1->GetDebug() || p2->GetDebug()) && verbose) printf("balance: %f - %f; ", p1sensitivity, p2sensitivity);

      p1sensitivity += clamp(p1->GetDecayingPositionOffsetLength() * 10.0f, 0.0f, 1.0f);
      p2sensitivity += clamp(p2->GetDecayingPositionOffsetLength() * 10.0f, 0.0f, 1.0f);

      if ((p1->GetDebug() || p2->GetDebug()) && verbose) printf("decposoffset: %f - %f", p1sensitivity, p2sensitivity);

      // penetration
      float penetrationWeight = 6.0f;
      float penetration = ( (p1->GetPosition() + p1->GetMovement() * 0.03f) - (p2->GetPosition() + p2->GetMovement() * 0.03f) ).GetLength();
      //if (p1->GetDebug() || p2->GetDebug()) printf("penetration: %f\n", pow(1.0f - NormalizedClamp(penetration, 0.0f, bouncePlayerRadius * 2.0f), 0.4f));
      p1sensitivity += pow(1.0f - NormalizedClamp(penetration, 0.0f, bouncePlayerRadius * 2.0f), 0.4f) * penetrationWeight;
      p2sensitivity += pow(1.0f - NormalizedClamp(penetration, 0.0f, bouncePlayerRadius * 2.0f), 0.4f) * penetrationWeight;

      if ((p1->GetDebug() || p2->GetDebug()) && verbose) printf("penetration: %f - %f\n", p1sensitivity, p2sensitivity);

      // ball proximity (usually means: stability is less because we sacrifice balance to control the ball)
      float p1BallDistance = (GetBall()->Predict(10).Get2D() - p1->GetPosition()).GetLength();
      float p2BallDistance = (GetBall()->Predict(10).Get2D() - p2->GetPosition()).GetLength();
      p1sensitivity += 1.0f - NormalizedClamp(p1BallDistance, 0.0f, 0.7f);
      p2sensitivity += 1.0f - NormalizedClamp(p2BallDistance, 0.0f, 0.7f);

      if ((p1->GetDebug() || p2->GetDebug()) && verbose) printf("ball proximity: %f - %f\n", p1sensitivity, p2sensitivity);

      // divided by elements active
      p1sensitivity /= 5.0f + balanceWeight + penetrationWeight;
      p2sensitivity /= 5.0f + balanceWeight + penetrationWeight;
      if (Carreira::Get().ComABola()) { if (p1 == Carreira::Get().Atleta()) p1sensitivity *= 0.82f; if (p2 == Carreira::Get().Atleta()) p2sensitivity *= 0.82f; } // encostar no atleta nao derruba tao facil

      float trip0threshold = 0.38f;
      float trip1threshold = 0.48f;
      float trip2threshold = 0.58f;

      if (p1sensitivity > trip0threshold) {
        int tripType = 0;
        if (p1sensitivity > trip1threshold) tripType = 1;
        if (p1sensitivity > trip2threshold) tripType = 2;
        if (tripType > 0) {
          p1->TripMe((p1->GetMovement() * 0.1f + p2->GetMovement() * 0.06f + bounceVec * 1.0f).GetNormalized(bounceVec), tripType);
          referee->TripNotice(p1, p2, tripType);
        }
      }
      if (p2sensitivity > trip0threshold) {
        int tripType = 0;
        if (p2sensitivity > trip1threshold) tripType = 1;
        if (p2sensitivity > trip2threshold) tripType = 2;
        if (tripType > 0) {
          p2->TripMe((p2->GetMovement() * 0.1f + p1->GetMovement() * 0.06f - bounceVec * 1.0f).GetNormalized(-bounceVec), tripType);
          referee->TripNotice(p2, p1, tripType);
        }
      }

    } // within either bump, similar or trip range

  }


  // check for tackling collisions

  int tackle = 0;
  if ((p1->GetCurrentFunctionType() == e_FunctionType_Sliding || p1->GetCurrentFunctionType() == e_FunctionType_Interfere) && p1->GetFrameNum() > 5 && p1->GetFrameNum() < 28) tackle += 1;
  if ((p2->GetCurrentFunctionType() == e_FunctionType_Sliding || p2->GetCurrentFunctionType() == e_FunctionType_Interfere) && p2->GetFrameNum() > 5 && p2->GetFrameNum() < 28) tackle += 2;
  if (distance < 2.0f && tackle > 0 && tackle < 3) { // if tackle is 3, ignore both
    std::list < boost::intrusive_ptr<Geometry> > tacklerObjectList;
    std::list < boost::intrusive_ptr<Geometry> > victimObjectList;
    /*
    if (tackle == 0) { // todo: this way, p1 would have an advantage
      if (p1->GetCurrentFunctionType() == e_FunctionType_Trap ||
          p1->GetCurrentFunctionType() == e_FunctionType_ShortPass ||
          p1->GetCurrentFunctionType() == e_FunctionType_LongPass ||
          p1->GetCurrentFunctionType() == e_FunctionType_HighPass ||
          p1->GetCurrentFunctionType() == e_FunctionType_Shot ||
          p1->GetCurrentFunctionType() == e_FunctionType_Interfere) {
        p1->GetHumanoidNode()->GetObjects(e_ObjectType_Geometry, tacklerObjectList);
        p2->GetHumanoidNode()->GetObjects(e_ObjectType_Geometry, victimObjectList);
        p1action = true;
      }
      else if (p2->GetCurrentFunctionType() == e_FunctionType_Trap ||
               p2->GetCurrentFunctionType() == e_FunctionType_ShortPass ||
               p2->GetCurrentFunctionType() == e_FunctionType_LongPass ||
               p2->GetCurrentFunctionType() == e_FunctionType_HighPass ||
               p2->GetCurrentFunctionType() == e_FunctionType_Shot ||
               p2->GetCurrentFunctionType() == e_FunctionType_Interfere) {
        p2->GetHumanoidNode()->GetObjects(e_ObjectType_Geometry, tacklerObjectList);
        p1->GetHumanoidNode()->GetObjects(e_ObjectType_Geometry, victimObjectList);
        p2action = true;
      }
    }
    */
    if (tackle == 1) {
      p1->GetHumanoidNode()->GetObjects(e_ObjectType_Geometry, tacklerObjectList);
      p2->GetHumanoidNode()->GetObjects(e_ObjectType_Geometry, victimObjectList);
    }
    if (tackle == 2) {
      p2->GetHumanoidNode()->GetObjects(e_ObjectType_Geometry, tacklerObjectList);
      p1->GetHumanoidNode()->GetObjects(e_ObjectType_Geometry, victimObjectList);
    }

    // iterate through all body parts of tackler
    std::list < boost::intrusive_ptr<Geometry> >::iterator objIter = tacklerObjectList.begin();
    while (objIter != tacklerObjectList.end()) {

      AABB objAABB = (*objIter)->GetAABB();

      // make a tad smaller: AABBs are usually too large.
      objAABB.minxyz += 0.1f;
      objAABB.maxxyz -= 0.1f;

      std::list < boost::intrusive_ptr<Geometry> >::iterator victimIter = victimObjectList.begin();
      while (victimIter != victimObjectList.end()) {

        std::string bodyPartName = (*victimIter)->GetName();
        if (bodyPartName.compare("left_foot") == 0 || bodyPartName.compare("right_foot") == 0 ||
            bodyPartName.compare("left_lowerleg") == 0 || bodyPartName.compare("right_lowerleg") == 0
            /*bodyPartName == "left_upperleg" || bodyPartName == "right_upperleg"*/) {
          if (objAABB.Intersects((*victimIter)->GetAABB())) {
            //printf("HIT: %s hits %s\n", (*objIter)->GetName().c_str(), (*victimIter)->GetName().c_str());

            if (tackle == 1) {
              if (p1->GetFrameNum() > 10 && p1->GetFrameNum() < p1->GetFrameCount() - 6) {
                Vector3 tripVec = p2->GetDirectionVec();
                int tripType = 3; // sliding
                if (p1->GetCurrentFunctionType() == e_FunctionType_Interfere) tripType = 1; // was 2
                p2->TripMe(tripVec, tripType);
                referee->TripNotice(p2, p1, tripType);
              }
            }
            if (tackle == 2) {
              if (p2->GetFrameNum() > 10 && p2->GetFrameNum() < p2->GetFrameCount() - 6) {
                Vector3 tripVec = p1->GetDirectionVec();
                int tripType = 3; // sliding
                if (p2->GetCurrentFunctionType() == e_FunctionType_Interfere) tripType = 1; // was 2
                p1->TripMe(tripVec, tripType);
                referee->TripNotice(p1, p2, tripType);
              }
            }
            break;
          }
        }

        victimIter++;
      }

      objIter++;
    }
  }

}

void Match::CheckBallCollisions() {

  // todo: rewrite this function, this SHIT is UNREADABLE!!!111 olololololo

  //printf("%i - %i hihi\n", actualTime_ms, lastBodyBallCollisionTime_ms + 150);
  if (actualTime_ms <= lastBodyBallCollisionTime_ms + 150) return;

  std::vector<Player*> players;
  GetTeam(0)->GetActivePlayers(players);
  GetTeam(1)->GetActivePlayers(players);

  std::list < boost::intrusive_ptr<Geometry> > objectList;
  Vector3 bounceVec;
  float bias = 0.0;
  int bounceCount = 0; // this shit is shit, average properly in combination with bias or something like that

  //printf("lasttouchbias: %f, isnul?: %s\n", GetLastTouchBias(200), GetLastTouchBias(200) == 0.0f ? "true" : "false");
  for (int i = 0; i < (signed int)players.size(); i++) {

    bool biggestRatio = false;
    int teamID = players[i]->GetTeam()->GetID();

    int touchTimeThreshold_ms = 200;//700;
    float oppLastTouchBias = GetTeam(abs(teamID - 1))->GetLastTouchBias(touchTimeThreshold_ms);
    float lastTouchBias = players[i]->GetLastTouchBias(touchTimeThreshold_ms);
    float oppLastTouchBiasLong = GetTeam(abs(teamID - 1))->GetLastTouchBias(1600);

    if (lastTouchBias <= 0.01f && oppLastTouchBias > 0.01f/* && ballTowardsPlayer*/) { // cannot collide if opp didn't recently touch ball (we would be able to predict ball by then), or if player itself already did (to overcome the 'perpetuum collision' problem, and to allow for 'controlled ball collisions' in humanoid class)

      bool collisionAnim = false;
      if (players[i]->GetCurrentFunctionType() == e_FunctionType_Movement || players[i]->GetCurrentFunctionType() == e_FunctionType_Trip || players[i]->GetCurrentFunctionType() == e_FunctionType_Sliding || players[i]->GetCurrentFunctionType() == e_FunctionType_Interfere || players[i]->GetCurrentFunctionType() == e_FunctionType_Deflect) collisionAnim = true;
      bool onlyWhenDirectionChangedUnexpectedly = false;
      if (players[i]->GetCurrentFunctionType() == e_FunctionType_Interfere || players[i]->GetCurrentFunctionType() == e_FunctionType_Deflect) onlyWhenDirectionChangedUnexpectedly = true;

      bool directionChangedUnexpectedly = false;
      if (onlyWhenDirectionChangedUnexpectedly) {
        float unexpectedDistance = (GetMentalImage(players[i]->GetController()->GetReactionTime_ms() + players[i]->GetFrameNum() * 10)->GetBallPrediction(1000) - GetBall()->Predict(1000)).GetLength(); // mental image from when the anim began
        if (unexpectedDistance > 0.5f) directionChangedUnexpectedly = true;
      }
      // todo: this is the temp workaround version
      //if (onlyWhenDirectionChangedUnexpectedly) directionChangedUnexpectedly = true;

      if (Verbose()) if (players[i]->GetCurrentFunctionType() == e_FunctionType_Deflect) {
        printf("onlyWhenDirectionChangedUnexpectedly: %i, directionChangedUnexpectedly: %i\n", onlyWhenDirectionChangedUnexpectedly, directionChangedUnexpectedly);
      }

      if (collisionAnim && !players[i]->HasUniquePossession() && (onlyWhenDirectionChangedUnexpectedly == directionChangedUnexpectedly)) {

        float boundingBoxSizeOffset = -0.1f; // fake a big AABB for more blocking fun, or a small one for less bouncy bounce
        if (!players[i]->HasPossession()) boundingBoxSizeOffset += 0.03f; else
                                          boundingBoxSizeOffset -= 0.03f;

        if (players[i]->GetCurrentFunctionType() == e_FunctionType_Sliding || players[i]->GetCurrentFunctionType() == e_FunctionType_Interfere) {
          boundingBoxSizeOffset += 0.1f;
        }
        if (players[i]->GetCurrentFunctionType() == e_FunctionType_Deflect) {
          boundingBoxSizeOffset += 0.2f;
        }

        if (((players[i]->GetPosition() + Vector3(0, 0, 0.8f)) - ball->Predict(0)).GetLength() < 2.5f) { // premature optimization is the root of all evil :D
          players[i]->GetHumanoidNode()->GetObjects(e_ObjectType_Geometry, objectList);

          std::list < boost::intrusive_ptr<Geometry> >::iterator objIter = objectList.begin();
          while (objIter != objectList.end()) {

            AABB objAABB = (*objIter)->GetAABB();
            float ballRadius = 0.11f + boundingBoxSizeOffset;
            if (objAABB.Intersects(ball->Predict(0), ballRadius)) {
              if (Verbose()) printf("HIT: %s\n", (*objIter)->GetName().c_str());

              if (players[i] == players[i]->GetTeam()->GetDesignatedTeamPossessionPlayer() && GetLastTouchBias(200) < 0.01f) { // todo: use reaction time stat

                players[i]->TriggerControlledBallCollision();

              } else {

                // todonow: average bouncevec and bias together per hit
                float movementBias = oppLastTouchBias * 0.8f + 0.2f;
                bounceVec += (ball->Predict(0) - (*objIter)->GetDerivedPosition()).GetNormalized(Vector3(0)) * movementBias + players[i]->GetMovement() * (1.0f - movementBias);
                bounceCount++;
                players[i]->GetTeam()->SetLastTouchPlayer(players[i], e_TouchType_Accidental);
                Vector3 aabbCenter;
                objAABB.GetCenter(aabbCenter);
                bias += (1.0f - clamp(((ball->Predict(0) - aabbCenter).GetLength() - ballRadius) / objAABB.GetRadius(), 0.0f, 1.0f)) * 0.9f + 0.1f;

              }

            }

            objIter++;
          }

        }

      }
    }
  }

  if (bias > 0.0f) {
    bounceVec /= (bounceCount * 1.0f);
    bounceVec.coords[2] *= 0.6f;
    bounceVec.Normalize();
    Vector3 currentMovement = ball->GetMovement();
    Vector3 fullCollisionVec = (bounceVec * 6.0f) + (bounceVec * currentMovement.GetLength() * 0.6f) + (currentMovement * -0.2f);
    bias = clamp(bias, 0.0f, 1.0f);
    bias = bias * 0.5f + 0.5f;
    Vector3 resultVector = fullCollisionVec * bias + currentMovement * (1.0f - bias);
    if (resultVector.GetLength() > currentMovement.GetLength()) resultVector = resultVector.GetNormalized(0) * currentMovement.GetLength();
    //resultVector = resultVector.GetNormalized(0) * (currentMovement.GetLength() * 0.7f + resultVector.GetLength() * 0.3f); // EXPERIMENT!
    resultVector *= 0.7f;

    ball->Touch(resultVector);
    ball->SetRotation(random(-30, 30), random(-30, 30), random(-30, 30), 0.5f * bias);
#ifndef GPFB_HEADLESS
#ifndef GPFB_HEADLESS
    ball->TriggerBallTouchSound(pow(NormalizedClamp(resultVector.GetLength(), 4.0f, 40.0f), 0.7f));
#endif
#endif

    lastBodyBallCollisionTime_ms = actualTime_ms;
  }

}

#ifndef GPFB_HEADLESS
void Match::FollowCamera(Quaternion &orientation, Quaternion &nodeOrientation, Vector3 &position, float &FOV, const Vector3 &targetPosition, float zoom) {
  orientation.SetAngleAxis(0.4f * pi, Vector3(1, 0, 0));
  nodeOrientation.SetAngleAxis(targetPosition.GetAngle2D() + 1.5 * pi, Vector3(0, 0, 1));
  position = targetPosition - targetPosition.Get2D().GetNormalized(Vector3(0, -1, 0)) * 10 * (1.0f / zoom) + Vector3(0, 0, 3);
  FOV = 60.0f;
}

void Match::SetReplayCamera(int camType, const Vector3 &target, float modifierValue) {

  switch (camType) {

    // default wide view
    case 0:
      {
      float zoom = 1.0f + modifierValue * 0.5f;
      cameraFOV = 30 * zoom;
      cameraNodePosition = Vector3(target.coords[0], target.coords[1] - 50.0f, 20.0f);
      cameraOrientation.SetAngleAxis(0.37f * pi, Vector3(1, 0, 0));
      cameraNodeOrientation = QUATERNION_IDENTITY;
      cameraNearCap = 20.0f;
      cameraFarCap = 250.0f;
      }
      break;

    // behind goal
    case 1:
      {
      signed int side = -1;
      if (target.coords[0] > 0) side = 1;
      float zoom = 1.0f + modifierValue * 0.5f;
      cameraNodePosition = Vector3(70 * side, -30, 20);
      float targetDist = clamp((cameraNodePosition - target).GetLength() / 100.0f, 0.2f, 1.0f);
      cameraFOV = (56 - targetDist * 50) * zoom;
      cameraOrientation.SetAngleAxis((0.3f + targetDist * 0.15f) * pi, Vector3(1, 0, 0));
      cameraNodeOrientation.SetAngleAxis((target - cameraNodePosition).GetAngle2D() + 1.5f * pi, Vector3(0, 0, 1));
      cameraNearCap = 20.0;
      cameraFarCap = 250.0;
      }
      break;

    // close, rotateable
    case 2:
      {
      radian rot = modifierValue * pi;
      cameraNodePosition = target + Vector3(sin(rot), cos(rot), 0.18f) * 10;
      cameraFOV = 30;
      cameraOrientation.SetAngleAxis(0.45f * pi, Vector3(1, 0, 0));
      cameraNodeOrientation.SetAngleAxis((target - cameraNodePosition).GetAngle2D() + 1.5f * pi, Vector3(0, 0, 1));
      cameraNearCap = 1.0;
      cameraFarCap = 250.0;
      }
      break;

    // birds-eye
    case 3:
      {
      cameraNodePosition = target + Vector3(0, 0, 40 + modifierValue * 20);
      cameraFOV = 30;
      cameraOrientation = QUATERNION_IDENTITY;
      cameraNodeOrientation = QUATERNION_IDENTITY;
      cameraNearCap = 10.0;
      cameraFarCap = 100.0;
      }
      break;

    default:
      break;

  }

}
#endif

#ifndef GPFB_HEADLESS
int Match::GetReplaySize_ms() {
  return replaySize_ms;
}

int Match::GetReplayCamCount() {
  return 4;
}
#endif

#ifndef GPFB_HEADLESS
void Match::ProcessReplayMessages() {

  replayState.Lock();
  if (replayState->dirty) {
    //printf("dirty replay state\n");
    ApplyReplayFrame(replayState->viewTime_ms);
#ifndef GPFB_HEADLESS
    Vector3 replayTarget = GetBall()->GetBallGeom()->GetDerivedPosition();
    SetReplayCamera(replayState->cam, replayTarget, replayState->modifierValue);
#endif
    replayState->dirty = false;
  }
  replayState.Unlock();

}

void Match::SetCameraSettings(float zoom, float height, float fov, float angleFactor) {
  cameraUserZoom = zoom;
  cameraUserHeight = height;
  cameraUserFOV = fov;
  cameraUserAngleFactor = angleFactor;
  if (context && context->config) {
    context->config->Set("camera_zoom", zoom);
    context->config->Set("camera_height", height);
    context->config->Set("camera_fov", fov);
    context->config->Set("camera_anglefactor", angleFactor);
    context->config->SaveFile(GetConfigFilename());
  }
}

void Match::TriggerHighlightReplay(int rewind_ms) {
  if (replay.empty()) return;
  unsigned long now = GetActualTime_ms();
  signed long start = (signed long)now - rewind_ms;
  unsigned long viewTime = std::max((signed long)10, start);
  replayState.Lock();
  replayState->viewTime_ms = viewTime;
  replayState->cam = 1;
  replayState->modifierValue = 0.0f;
  replayState->dirty = true;
  replayState.Unlock();
  SetAutoUpdateIngameCamera(false);
  ProcessReplayMessages();
}

void Match::StepReplay(int offset_ms) {
  if (replay.empty()) return;
  unsigned long now = GetActualTime_ms();
  replayState.Lock();
  replayState->viewTime_ms = std::min(now, (unsigned long)(replayState->viewTime_ms + offset_ms));
  replayState->dirty = true;
  replayState.Unlock();
  ProcessReplayMessages();
}
#endif

#ifndef GPFB_HEADLESS
void Match::PrepareGoalNetting() {

  // collect vertices into nettingMeshes[0..1]
  std::vector < MaterializedTriangleMesh > &triangleMesh = boost::static_pointer_cast<Geometry>(goalsNode->GetObject("goals"))->GetGeometryData()->GetResource()->GetTriangleMeshesRef();

  for (unsigned int m = 0; m < triangleMesh.size(); m++) {
    for (int i = 0; i < triangleMesh.at(m).verticesDataSize / GetTriangleMeshElementCount(); i+= 3) {
      int goalID = -1;
      if (triangleMesh.at(m).vertices[i + 0] < -pitchHalfW - 0.06f) goalID = 0; // don't catch woodwork, only netting.. DIRTY HAXX
      if (triangleMesh.at(m).vertices[i + 0] >  pitchHalfW + 0.06f) goalID = 1;
      if (goalID >= 0) {
        nettingMeshesSrc[goalID].push_back(Vector3(triangleMesh.at(m).vertices[i + 0], triangleMesh.at(m).vertices[i + 1], triangleMesh.at(m).vertices[i + 2]));
        nettingMeshes[goalID].push_back(&(triangleMesh.at(m).vertices[i]));
      }
    }
  }

}

void Match::UpdateGoalNetting(bool ballTouchesNet) {

  if (acabamento.Ligado()) return;  // a rede nova cuida do proprio pano
  nettingHasChanged = false;
  int sideID = (ball->GetBallGeom()->GetPosition().coords[0] < 0) ? 0 : 1;
  if (ballTouchesNet) {
    // find vertex closest to ball
    float shortestDistance = 100000.0f;
    //int shortestDistanceID = 0;
    for (unsigned int i = 0; i < nettingMeshes[sideID].size(); i++) {
      Vector3 vertex = nettingMeshesSrc[sideID][i];
      float distance = vertex.GetDistance(ball->GetBallGeom()->GetPosition());
      if (distance < shortestDistance) {
        shortestDistance = distance;
        //shortestDistanceID = i;
      }
    }

    // pull vertices towards ball - the closer, the more intense
    for (unsigned int i = 0; i < nettingMeshes[sideID].size(); i++) {
      const Vector3 &vertex = nettingMeshesSrc[sideID][i];
      float falloffDistance = 4.0f;
      //float influenceBias = clamp(1.0f - (vertex.GetDistance(ball->GetBallGeom()->GetPosition()) - shortestDistance) / falloffDistance, 0.0f, 1.0f);
      float influenceBias = pow(clamp((shortestDistance + 0.0001f) / (vertex.GetDistance(ball->GetBallGeom()->GetPosition()) + 0.0001f), 0.0f, 1.0f), 1.5f);
      // net is stuck to woodwork so lay off there
      float woodworkTensionBiasInv = clamp((fabs(ball->GetBallGeom()->GetPosition().coords[0]) - pitchHalfW) * 2.0f, 0.0f, 1.0f);
      influenceBias *= woodworkTensionBiasInv;
      // http://www.wolframalpha.com/input/?i=sin%28x+*+pi+-+0.5+*+pi%29+*+0.5+%2B+0.5+from+x+%3D+0+to+1
      influenceBias = sin(influenceBias * pi - 0.5f * pi) * 0.5f + 0.5f;
      if (influenceBias > 0.0f) {
        Vector3 result = vertex * (1.0f - influenceBias) + ball->GetBallGeom()->GetPosition() * influenceBias;
        static_cast<float*>(nettingMeshes[sideID][i])[0] = result.coords[0];
        static_cast<float*>(nettingMeshes[sideID][i])[1] = result.coords[1];
        static_cast<float*>(nettingMeshes[sideID][i])[2] = result.coords[2];
      }
    }
    resetNetting = true; // make sure to reset next time
    nettingHasChanged = true;

  } else if (resetNetting) { // ball doesn't touch net (anymore), reset
    for (int sideID = 0; sideID < 2; sideID++) {
      for (unsigned int i = 0; i < nettingMeshes[sideID].size(); i++) {
        static_cast<float*>(nettingMeshes[sideID][i])[0] = nettingMeshesSrc[sideID][i].coords[0];
        static_cast<float*>(nettingMeshes[sideID][i])[1] = nettingMeshesSrc[sideID][i].coords[1];
        static_cast<float*>(nettingMeshes[sideID][i])[2] = nettingMeshesSrc[sideID][i].coords[2];
      }
    }
    resetNetting = false;
    nettingHasChanged = true;
  }

}

void Match::UploadGoalNetting() {
  if (acabamento.Ligado()) { acabamento.Quadro(ball->GetBallGeom()->GetDerivedPosition(), sunNode->GetObject("sun")->GetDerivedPosition().GetNormalized(Vector3(0, 0, 1)), camera->GetDerivedPosition(), EnvironmentManager::GetInstance().GetTime_ms()); return; }
  if (nettingHasChanged) {
    boost::static_pointer_cast<Geometry>(goalsNode->GetObject("goals"))->OnUpdateGeometryData(false);
  }
}
#endif

/*
void Match::AddMissingAnim(const MissingAnim &someAnim) {
  bool found = false;
  for (unsigned int i = 0; i < missingAnims.size(); i++) {
    if (someAnim == missingAnims.at(i)) {
      missingAnims.at(i).angleDifference = (missingAnims.at(i).angleDifference * missingAnims.at(i).timesMissed + someAnim.angleDifference) / (missingAnims.at(i).timesMissed + 1.0f);
      missingAnims.at(i).timesMissed++;
      found = true;
      break;
    }
  }
  if (!found) {
    missingAnims.push_back(someAnim);
  }
}
*/
