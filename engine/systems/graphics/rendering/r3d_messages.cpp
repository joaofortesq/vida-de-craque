// written by bastiaan konings schuiling 2008 - 2014
// this work is public domain. the code is undocumented, scruffy, untested, and should generally not be used for anything important.
// i do not offer support, so don't ask. to be used for inspiration :)

#include <cstdlib>
#include <string>
#include "r3d_messages.hpp"

#include "../resources/texture.hpp"
#include "base/profiler.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>

namespace blunted {

  EstadoCidade g_cidade;
  EstadoEfeitos g_efeitos;

  // Escolhe a variante do acabamento (bordas, chuva, noite) e manda so o que ela usa
  static std::string Acabamento(Renderer3D *r, const std::string &base, bool fora, bool halo, bool &chove) {
    chove = fora && g_efeitos.chuva > 0.01f; const int outras = (chove ? 2 : 0) | (halo ? 4 : 0), partes = outras | (g_efeitos.bordas > 0.5f ? 1 : 0);
    static std::string ult; static int ultP = -1; if (base != ult || partes != ultP) { ult = base; ultP = partes; r->Variante(base, outras); }   // a versao mais leve ja fica pronta, para trocar sem engasgo
    const std::string f = r->Variante(base, partes); chove = chove && f != base; r->UseShader(f); return f;
  }
  static void MandaChuva(Renderer3D *r, const std::string &f, float noite) {
    static const std::chrono::steady_clock::time_point zero = std::chrono::steady_clock::now(); const float t = std::fmod(std::chrono::duration<float>(std::chrono::steady_clock::now() - zero).count(), 600.0f);
    r->SetUniformFloat3(f, "chuva", g_efeitos.chuva, t, g_efeitos.camadas); r->SetUniformFloat(f, "chuvaClara", 1.0f - noite * 0.45f);
  }
  EstadoCampo g_campo;

  void EstadoCampo::Prepara() {
    const char *luz = std::getenv("VDC_LUZ"), *leve = std::getenv("VDC_LEVE");
    nova = !(luz && std::string(luz) == "classica");
    cenario = false; sobra = 0.80f; torcida[3] = torcida[6] = 999;
    relva = false; { boost::mutex::scoped_lock l(travaChao); marcas.clear(); pedacos.clear(); }
    telaW = telaH = 0; desenhou = false;  // outra partida no mesmo processo comeca do zero
    unica = nova && leve && std::string(leve) == "1";
    mapaSombra = nova && !(leve && std::string(leve) == "1") ? 2048 : 1024;  // so na Alta: sao 8 MB em vez de 2
  }


  bool R3DM_SortVertexBufferQueueEntries(const VertexBufferQueueEntry &vb1, const VertexBufferQueueEntry &vb2) {
    return vb1.vertexBuffer->GetResource()->GetID() < vb2.vertexBuffer->GetResource()->GetID();
  }

  // Distancia do olho ate a caixa da peca, ao quadrado
  static float LongeDoOlho(const AABB &c, const Vector3 &o) {
    float d = 0;
    for (int i = 0; i < 3; i++) { float k = std::max(std::max(c.minxyz.coords[i] - o.coords[i], o.coords[i] - c.maxxyz.coords[i]), 0.0f); d += k * k; }
    return d;
  }

  bool Renderer3DMessage_RenderView::Execute(void *caller) {

    auto renderStart = std::chrono::steady_clock::now();
    float geomMs = 0.0f;
    float ambMs = 0.0f;
    float lightMs = 0.0f;
    float postMs = 0.0f;

    Renderer3D *renderer = static_cast<Renderer3D*>(caller);

    renderer->ClearBuffer(Vector3(0, 0, 0), false, true);

    View &view = renderer->GetView(viewID);

    Matrix4 projectionMatrix = renderer->CreatePerspectiveMatrix(view.width / (view.height * 1.0f), buffer.cameraNearCap, buffer.cameraFarCap);
    Matrix4 viewMatrix = buffer.cameraMatrix;


    // not sorting actually seems to be fastest atm. (the sorting being slower than the performance win by reducing state changes)
    //std::sort(buffer.visibleGeometry.begin(), buffer.visibleGeometry.end(), R3DM_SortVertexBufferQueueEntries);
    //printf("%i entries\n", buffer.visibleGeometry.size());
    //buffer.visibleGeometry.sort(SortVertexBufferQueueEntries);

    int width;
    int height;
    int bpp;
    renderer->GetContextSize(width, height, bpp);
    // opengl window starts lower left, so invert y
    //printf("%i %i %i %i\n", view.x, height - view.y, view.width, view.height);
    renderer->SetViewport(view.x, height - (view.y + view.height), view.width, view.height);

    renderer->SetFOV(buffer.cameraFOV);

    float depthParamNear = buffer.cameraFarCap / (buffer.cameraFarCap - buffer.cameraNearCap);
    float depthParamFar = (buffer.cameraFarCap * buffer.cameraNearCap) / (buffer.cameraNearCap - buffer.cameraFarCap);

    std::vector<e_TargetAttachment> targets;


    // render skybox

    if (buffer.skyboxes.size() > 0) { // todo: use shader?
      Matrix4 skyboxMatrix = viewMatrix;
      skyboxMatrix.SetTranslation(Vector3(0, 0, 0));
      //XX renderer->SetMatrixMode(e_MatrixMode_ModelView);
      //XX renderer->LoadMatrix(skyboxMatrix);

      renderer->UseShader("");

      //renderer->SetMatrix("viewMatrix", buffer.cameraMatrix);

      targets.push_back(e_TargetAttachment_Back);
      renderer->SetRenderTargets(targets);
      targets.clear();

      //renderer->ClearBuffer(Vector3(0, 0, 0), true, true);
      renderer->SetCullingMode(e_CullingMode_Back);
      renderer->SetBlendingMode(e_BlendingMode_Off);
      renderer->SetDepthFunction(e_DepthFunction_Less);
      renderer->SetDepthTesting(false);
      renderer->SetDepthMask(false);
      renderer->RenderVertexBuffer(buffer.skyboxes, e_RenderMode_Diffuse);
      renderer->SetDepthMask(true);
      renderer->SetDepthTesting(true);
    }


    // render vertexbuffers


    // pre z phase

    // disabled: geometry phase is already doing this, right?
    // enabled again: the geometry phase writes to the gbuffer, this writes to the accumbuffer that the lighting uses
    // disabled again: seems to work without z-phase, even with ambient phase on z equal. i guess the depth buffer is kept indepedently of the bound frame buffer.
    // disabled again: alpha pass (lame transparency) won't work with this

    bool zphase = false;
    if (zphase) {
      //XXrenderer->SetMatrixMode(e_MatrixMode_ModelView);

      renderer->SetMatrix("projectionMatrix", projectionMatrix);
      renderer->SetMatrix("viewMatrix", viewMatrix);

      renderer->UseShader("zphase");

      renderer->BindFrameBuffer(view.gBufferID);

      targets.push_back(e_TargetAttachment_None);
      renderer->SetRenderTargets(targets);
      targets.clear();

      renderer->SetCullingMode(e_CullingMode_Back);
      renderer->SetBlendingMode(e_BlendingMode_Off);
      renderer->SetDepthFunction(e_DepthFunction_Less);
      renderer->SetDepthTesting(true);
      renderer->SetDepthMask(true);
      renderer->ClearBuffer(Vector3(0, 0, 0), true, false);
      renderer->RenderVertexBuffer(buffer.visibleGeometry, e_RenderMode_GeometryOnly);
    }



    // geometry phase
    auto geomStart = std::chrono::steady_clock::now();

    renderer->UseShader("simple");

    renderer->BindFrameBuffer(view.gBufferID);

    // framebuffer starts at lower left 0,0
    const bool campoMenor = g_campo.Unica() && g_campo.telaW > 0 && g_campo.telaW < view.width;
    const bool menor = g_cidade.ligada && g_cidade.telaW > 0 && g_cidade.telaW < view.width;
    const int vw = menor ? g_cidade.telaW : campoMenor ? g_campo.telaW : view.width, vh = menor ? g_cidade.telaH : campoMenor ? g_campo.telaH : view.height;
    renderer->SetViewport(0, 0, vw, vh);

    renderer->SetMatrix("projectionMatrix", projectionMatrix);
    renderer->SetMatrix("viewMatrix", viewMatrix);

    // work-around ati bug: clearing z with color buffers attached could be slow
    // http://www.infinity-universe.com/Infinity/index.php?option=com_content&task=view&id=105&Itemid=27
    //targets.push_back(e_TargetAttachment_Depth);

    targets.push_back(e_TargetAttachment_Color0);
    targets.push_back(e_TargetAttachment_Color1);
    if (!g_cidade.ligada && !g_campo.Unica()) targets.push_back(e_TargetAttachment_Color2);
    renderer->SetRenderTargets(targets);
    targets.clear();

    renderer->SetCullingMode(e_CullingMode_Back);
    renderer->SetBlendingMode(e_BlendingMode_Off);
    renderer->SetDepthTesting(true);

    if (zphase) {
      renderer->SetDepthFunction(e_DepthFunction_Equal); // changed from less
      renderer->SetDepthMask(false); // changed
      renderer->ClearBuffer(Vector3(0, 0, 0), false, true); // changed
    } else {
      renderer->SetDepthFunction(e_DepthFunction_Less);
      renderer->SetDepthMask(true);
      renderer->ClearBuffer(Vector3(0, 0, 0), true, true);
    }

    // Na cidade cada tipo de peca tem o seu programa: 1 rua e casa, 2 folha e letreiro; o resto segue como no estadio
    if (g_cidade.ligada) {
      std::deque<VertexBufferQueueEntry> tipo[3];
      for (const VertexBufferQueueEntry &e : buffer.visibleGeometry) {
        int k = e.vertexBufferIndices.empty() ? 0 : (int)(e.vertexBufferIndices.front().material.self_illumination.coords[1] + 0.5f);
        tipo[k < 0 || k > 2 ? 0 : k].push_back(e);
      }
      // de perto para longe: o que fica atras de uma casa nem chega a ser pintado
      Vector3 daqui = viewMatrix.GetInverse().GetTranslation();
      for (int k = 0; k < 3; k++) std::sort(tipo[k].begin(), tipo[k].end(), [&](const VertexBufferQueueEntry &x, const VertexBufferQueueEntry &y) { return LongeDoOlho(x.aabb, daqui) < LongeDoOlho(y.aabb, daqui); });
      renderer->RenderVertexBuffer(tipo[0], e_RenderMode_Full);
      renderer->SetCullingMode(e_CullingMode_Off);
      const char *nomes[3] = { "", "cidade", "recorte" };
      Matrix4 olho = viewMatrix.GetInverse();
      for (int k = 1; k < 3; k++) {
        renderer->UseShader(nomes[k]);
        renderer->SetMatrix("projectionMatrix", projectionMatrix);
        renderer->SetMatrix("viewMatrix", viewMatrix);
        renderer->SetUniformFloat3(nomes[k], "olho", olho.elements[3], olho.elements[7], olho.elements[11]);
        renderer->RenderVertexBuffer(tipo[k], e_RenderMode_Full);
      }
      renderer->SetCullingMode(e_CullingMode_Back);
    } else if (g_campo.cenario) { // campo: 0 gramado e gente em campo, 1 construcao, 2 alambrado e folha, 3 torcida, 4 gramado novo, 5 rede nova
      std::deque<VertexBufferQueueEntry> tipo[6];
      for (const VertexBufferQueueEntry &e : buffer.visibleGeometry) {
        int k = e.vertexBufferIndices.empty() ? 0 : (int)(e.vertexBufferIndices.front().material.self_illumination.coords[2] + 0.5f);
        tipo[k < 0 || k > 5 ? 0 : k].push_back(e);
      }
      renderer->RenderVertexBuffer(tipo[0], e_RenderMode_Full);
      const char *nomes[6] = { "", "estadio", "alambrado", "torcida", "relva", "rede" };
      Matrix4 olho = viewMatrix.GetInverse();
      Vector3 daqui = olho.GetTranslation();
      for (int k : { 1, 3, 2, 4, 5 }) {
        if (tipo[k].empty() && k != 5) continue;
        std::sort(tipo[k].begin(), tipo[k].end(), [&](const VertexBufferQueueEntry &x, const VertexBufferQueueEntry &y) { return LongeDoOlho(x.aabb, daqui) < LongeDoOlho(y.aabb, daqui); });
        if (k == 5) { // chao pronto: sombra de contato e marcas; depois os pedacos soltos e, por cima de tudo, a rede
          renderer->DesenhaChao(buffer.marcas, false, projectionMatrix, viewMatrix);
          renderer->DesenhaChao(buffer.pedacos, true, projectionMatrix, viewMatrix);
          if (tipo[5].empty()) continue;
          renderer->MisturaRede(true);
        }
        renderer->SetCullingMode(k == 1 || k == 4 ? e_CullingMode_Back : e_CullingMode_Off);
        renderer->UseShader(nomes[k]);
        renderer->SetMatrix("projectionMatrix", projectionMatrix);
        renderer->SetMatrix("viewMatrix", viewMatrix);
        renderer->SetUniformFloat3(nomes[k], "olho", daqui.coords[0], daqui.coords[1], daqui.coords[2]);
        if (k == 3) { const float *t = g_campo.torcida; renderer->SetUniformFloat3("torcida", "agora", t[0], t[1], t[2]); renderer->SetUniformFloat3("torcida", "gol", t[3], t[4], t[5]); renderer->SetUniformFloat3("torcida", "susto", t[6], t[7], t[8]); }
        if (k == 4) { const float *t = g_campo.relvaPar; renderer->SetUniformFloat3("relva", "relva", t[0], t[1], t[2]); renderer->SetUniformFloat3("relva", "barro", t[3], t[4], t[5]); }
        renderer->RenderVertexBuffer(tipo[k], e_RenderMode_Full);
        if (k == 5) renderer->MisturaRede(false);
      }
      renderer->SetCullingMode(e_CullingMode_Back);
    } else {
      renderer->RenderVertexBuffer(buffer.visibleGeometry, e_RenderMode_Full);
    }
    geomMs = std::chrono::duration<float, std::milli>(std::chrono::steady_clock::now() - geomStart).count();



    if (g_cidade.ligada) {
      bool chove; const std::string f = Acabamento(renderer, "fimcidade", g_cidade.sala[2] <= 0, false, chove);
      renderer->BindFrameBuffer(0);
      targets.push_back(e_TargetAttachment_Back);
      renderer->SetRenderTargets(targets);
      targets.clear();
      if (menor) renderer->SetViewport(0, 0, vw, vh); else renderer->SetViewport(view.x, height - (view.y + view.height), view.width, view.height);
      renderer->UseShader(f);
      renderer->SetTextureUnit(2);
      renderer->BindTexture(view.gBuffer_DepthTexID);
      renderer->SetTextureUnit(1);
      renderer->BindTexture(view.gBuffer_NormalTexID);
      renderer->SetTextureUnit(0);
      renderer->BindTexture(view.gBuffer_AlbedoTexID);

      Matrix4 m = viewMatrix.GetInverse();
      float ty = tan(buffer.cameraFOV * 0.5f * 3.14159265f / 180.0f), tx = ty * view.width / (view.height * 1.0f);
      renderer->SetUniformMatrix4(f, "inverseProjectionViewMatrix", (projectionMatrix * viewMatrix).GetInverse());
      renderer->SetUniformFloat2(f, "tela", vw, vh);
      renderer->SetUniformFloat2(f, "canto", menor ? 0 : view.x, menor ? 0 : height - (view.y + view.height));
      renderer->SetUniformFloat2(f, "usado", vw / (float)view.width, vh / (float)view.height);
      renderer->SetUniformFloat3(f, "olho", m.elements[3], m.elements[7], m.elements[11]);
      renderer->SetUniformFloat3(f, "ceuLado", m.elements[0] * tx, m.elements[4] * tx, m.elements[8] * tx);
      renderer->SetUniformFloat3(f, "ceuCima", m.elements[1] * ty, m.elements[5] * ty, m.elements[9] * ty);
      renderer->SetUniformFloat3(f, "ceuFrente", -m.elements[2], -m.elements[6], -m.elements[10]);
      renderer->SetUniformFloat3(f, "solDir", g_cidade.sol.coords[0], g_cidade.sol.coords[1], g_cidade.sol.coords[2]);
      renderer->SetUniformFloat(f, "luzCeu", g_cidade.luzCeu);
      renderer->SetUniformFloat2(f, "sala", g_cidade.sala[0], g_cidade.sala[1]);
      renderer->SetUniformFloat2(f, "meia", g_cidade.sala[2], g_cidade.sala[3]);
      renderer->SetUniformFloat3Array(f, "pes", 6, g_cidade.pes);
      renderer->SetUniformFloat2(f, "hora", g_cidade.noite, g_cidade.poente);
      renderer->SetUniformFloat3Array(f, "postes", 5, g_cidade.postes);
      if (chove) MandaChuva(renderer, f, g_cidade.noite);
      bool sombra = false;
      if (!buffer.visibleLights.empty()) {
        const LightQueueEntry &luz = buffer.visibleLights.front();
        renderer->SetUniformFloat3(f, "solCor", luz.color.coords[0], luz.color.coords[1], luz.color.coords[2]);
        if (luz.hasShadow) {
          sombra = true;
          renderer->SetTextureUnit(7);
          renderer->BindTexture(luz.shadowMapTexture->GetResource()->GetID());
          renderer->SetTextureUnit(0);
          Matrix4 meio(MATRIX4_IDENTITY);
          meio.SetTranslation(Vector3(0.5f, 0.5f, 0.5f));
          meio.SetScale(Vector3(0.5f, 0.5f, 0.5f));
          renderer->SetUniformMatrix4(f, "lightViewProjectionMatrix", meio * luz.lightProjectionMatrix * luz.lightViewMatrix);
        }
      }
      renderer->SetUniformFloat(f, "temSombra", sombra ? 1.0f : 0.0f);

      renderer->SetBlendingMode(e_BlendingMode_Off);
      renderer->SetDepthTesting(false);
      renderer->SetDepthMask(false);
      renderer->RenderOverlay2D();
      for (int u : { 7, 2, 1, 0 }) { renderer->SetTextureUnit(u); renderer->BindTexture(0); }
      renderer->SetDepthMask(true);
      renderer->UseShader("");
      renderer->SetViewport(0, 0, width, height);
      buffer.visibleGeometry.clear();
      buffer.visibleLights.clear();
      buffer.skyboxes.clear();
      PerformanceProfiler::GetInstance().RecordRenderTimes(std::chrono::duration<float, std::milli>(std::chrono::steady_clock::now() - renderStart).count(), geomMs, 0, 0, 0, 0);
      return true;
    }

    if (g_campo.Unica()) { // Leve e Media: uma passada no lugar de tres
      const bool halo = g_efeitos.haTorres && g_campo.noite > 0.4f; bool chove; const std::string f = Acabamento(renderer, "fimcampo", true, halo, chove);
      renderer->BindFrameBuffer(0);
      targets.push_back(e_TargetAttachment_Back);
      renderer->SetRenderTargets(targets);
      targets.clear();
      g_campo.desenhou = true;
      if (campoMenor) renderer->SetViewport(0, 0, vw, vh); else renderer->SetViewport(view.x, height - (view.y + view.height), view.width, view.height);
      renderer->UseShader(f);
      renderer->SetTextureUnit(2);
      renderer->BindTexture(view.gBuffer_DepthTexID);
      renderer->SetTextureUnit(1);
      renderer->BindTexture(view.gBuffer_NormalTexID);
      renderer->SetTextureUnit(0);
      renderer->BindTexture(view.gBuffer_AlbedoTexID);

      Matrix4 m = viewMatrix.GetInverse();
      float ty = tan(buffer.cameraFOV * 0.5f * 3.14159265f / 180.0f), tx = ty * view.width / (view.height * 1.0f);
      renderer->SetUniformMatrix4(f, "inverseProjectionViewMatrix", (projectionMatrix * viewMatrix).GetInverse());
      renderer->SetUniformFloat2(f, "tela", vw, vh);
      renderer->SetUniformFloat2(f, "canto", campoMenor ? 0 : view.x, campoMenor ? 0 : height - (view.y + view.height));
      renderer->SetUniformFloat2(f, "usado", vw / (float)view.width, vh / (float)view.height);
      renderer->SetUniformFloat3(f, "olho", m.elements[3], m.elements[7], m.elements[11]);
      renderer->SetUniformFloat3(f, "ceuLado", m.elements[0] * tx, m.elements[4] * tx, m.elements[8] * tx);
      renderer->SetUniformFloat3(f, "ceuCima", m.elements[1] * ty, m.elements[5] * ty, m.elements[9] * ty);
      renderer->SetUniformFloat3(f, "ceuFrente", -m.elements[2], -m.elements[6], -m.elements[10]);
      renderer->SetUniformFloat(f, "luzCeu", g_campo.luzCeu);
      renderer->SetUniformFloat2(f, "hora", g_campo.noite, g_campo.poente);
      renderer->SetUniformFloat2(f, "refletor", g_campo.refletor, g_campo.apoio);
      renderer->SetUniformFloat(f, "sobra", g_campo.sobra);
      if (chove) MandaChuva(renderer, f, g_campo.noite);
      if (halo && f != "fimcampo") { float h[12] = { 0 }; const Matrix4 pv = projectionMatrix * viewMatrix; const float zoom = 48.0f / std::max(20.0f, buffer.cameraFOV); // onde cada refletor cai na tela
        for (int i = 0; i < 4; i++) { const float *p = g_efeitos.torres + i * 3; float q[4]; for (int k = 0; k < 4; k++) q[k] = pv.elements[k * 4] * p[0] + pv.elements[k * 4 + 1] * p[1] + pv.elements[k * 4 + 2] * p[2] + pv.elements[k * 4 + 3];
          if (q[3] < 1 || std::fabs(q[0]) > q[3] * 1.6f || std::fabs(q[1]) > q[3] * 2.2f) continue; h[i * 3] = q[0] / q[3] * 0.5f + 0.5f; h[i * 3 + 1] = q[1] / q[3] * 0.5f + 0.5f; h[i * 3 + 2] = (0.26f + 0.16f * g_efeitos.chuva) * zoom * std::min(1.6f, std::max(0.7f, 75.0f / q[3])); }
        renderer->SetUniformFloat3Array(f, "halo", 4, h); }
      bool sombra = false;
      if (!buffer.visibleLights.empty()) {
        const LightQueueEntry &luz = buffer.visibleLights.front();
        Vector3 d = luz.position.GetNormalized(Vector3(0, 0, 1));
        renderer->SetUniformFloat3(f, "solDir", d.coords[0], d.coords[1], d.coords[2]);
        renderer->SetUniformFloat3(f, "solCor", luz.color.coords[0], luz.color.coords[1], luz.color.coords[2]);
        if (luz.hasShadow) {
          sombra = true;
          renderer->SetTextureUnit(7);
          renderer->BindTexture(luz.shadowMapTexture->GetResource()->GetID());
          renderer->SetTextureUnit(0);
          Matrix4 meio(MATRIX4_IDENTITY);
          meio.SetTranslation(Vector3(0.5f, 0.5f, 0.5f));
          meio.SetScale(Vector3(0.5f, 0.5f, 0.5f));
          renderer->SetUniformMatrix4(f, "lightViewProjectionMatrix", meio * luz.lightProjectionMatrix * luz.lightViewMatrix);
        }
      }
      renderer->SetUniformFloat(f, "temSombra", sombra ? 1.0f : 0.0f);

      renderer->SetBlendingMode(e_BlendingMode_Off);
      renderer->SetDepthTesting(false);
      renderer->SetDepthMask(false);
      renderer->RenderOverlay2D();
      for (int u : { 7, 2, 1, 0 }) { renderer->SetTextureUnit(u); renderer->BindTexture(0); }
      renderer->SetDepthMask(true);
      renderer->UseShader("");
      renderer->SetViewport(0, 0, width, height);
      buffer.visibleGeometry.clear();
      buffer.visibleLights.clear();
      buffer.skyboxes.clear();
      PerformanceProfiler::GetInstance().RecordRenderTimes(std::chrono::duration<float, std::milli>(std::chrono::steady_clock::now() - renderStart).count(), geomMs, 0, 0, 0, 0);
      return true;
    }

    // lighting phase

    // output goes to accumulation buffer
    renderer->BindFrameBuffer(view.accumBufferID);
    targets.push_back(e_TargetAttachment_Color0);
    targets.push_back(e_TargetAttachment_Color1);
    renderer->SetRenderTargets(targets);
    targets.clear();

    // blend the remaining
    renderer->SetTextureUnit(1);
    renderer->BindTexture(view.gBuffer_NormalTexID);
    renderer->SetTextureUnit(2);
    renderer->BindTexture(view.gBuffer_DepthTexID);
    renderer->SetTextureUnit(3);
    renderer->BindTexture(view.gBuffer_AuxTexID);
    renderer->SetTextureUnit(0);
    renderer->BindTexture(view.gBuffer_AlbedoTexID);

    //renderer->ClearBuffer(Vector3(0, 0, 0), false, true);

    // ambient
    auto ambStart = std::chrono::steady_clock::now();
    renderer->UseShader("ambient");

    renderer->SetUniformFloat("ambient", "contextWidth", (float)view.width);
    renderer->SetUniformFloat("ambient", "contextHeight", (float)view.height);
    renderer->SetUniformFloat("ambient", "contextX", (float)0);
    renderer->SetUniformFloat("ambient", "contextY", (float)0);
    renderer->SetUniformFloat2("ambient", "cameraClip", depthParamNear, depthParamFar);
    Matrix4 inverseProjectionViewMatrix = (projectionMatrix * viewMatrix).GetInverse();
    renderer->SetUniformMatrix4("ambient", "inverseProjectionViewMatrix", inverseProjectionViewMatrix);
    renderer->SetUniformMatrix4("ambient", "projectionMatrix", projectionMatrix);
    renderer->SetUniformMatrix4("ambient", "viewMatrix", viewMatrix);

    renderer->SetDepthTesting(false);
    renderer->SetDepthMask(false);

    renderer->RenderOverlay2D();
    ambMs = std::chrono::duration<float, std::milli>(std::chrono::steady_clock::now() - ambStart).count();

    // lights
    //renderer->SetMatrixMode(e_MatrixMode_ModelView);

    auto lightStart = std::chrono::steady_clock::now();
    renderer->UseShader("lighting");

    renderer->SetBlendingMode(e_BlendingMode_On);
    renderer->SetBlendingFunction(e_BlendingFunction_One, e_BlendingFunction_One);

    renderer->SetUniformFloat("lighting", "contextWidth", (float)view.width);
    renderer->SetUniformFloat("lighting", "contextHeight", (float)view.height);
    renderer->SetUniformFloat("lighting", "contextX", (float)0);
    renderer->SetUniformFloat("lighting", "contextY", (float)0);
    renderer->SetUniformMatrix4("lighting", "inverseProjectionViewMatrix", inverseProjectionViewMatrix);
    renderer->SetUniformMatrix4("lighting", "projectionMatrix", projectionMatrix);
    renderer->SetUniformMatrix4("lighting", "viewMatrix", viewMatrix);

    //renderer->SetUniformFloat2("lighting", "cameraClip", depthParamNear, depthParamFar);

    renderer->SetDepthTesting(false);
    renderer->SetDepthMask(false);

    renderer->RenderLights(buffer.visibleLights, projectionMatrix, viewMatrix);
    lightMs = std::chrono::duration<float, std::milli>(std::chrono::steady_clock::now() - lightStart).count();

    renderer->SetBlendingMode(e_BlendingMode_Off);
    renderer->SetDepthMask(true);
    renderer->SetCullingMode(e_CullingMode_Off);

    renderer->SetTextureUnit(1);
    renderer->BindTexture(0);
    renderer->SetTextureUnit(2);
    renderer->BindTexture(0);
    renderer->SetTextureUnit(3);
    renderer->BindTexture(0);
    renderer->SetTextureUnit(0);
    renderer->BindTexture(0);



    // render accumulation buffer with some nice postprocessing effects

    auto postStart = std::chrono::steady_clock::now();
    renderer->BindFrameBuffer(0);

    targets.push_back(e_TargetAttachment_Back);
    renderer->SetRenderTargets(targets);
    targets.clear();

    bool chove; const std::string fim = Acabamento(renderer, "postprocess", true, false, chove); g_campo.desenhou = true;

    //renderer->SetUniformFloat(fim, "brightness", (float)renderer->HDRGetOverallBrightness());

    renderer->SetUniformFloat(fim, "contextWidth", (float)view.width);
    renderer->SetUniformFloat(fim, "contextHeight", (float)view.height);
    renderer->SetUniformFloat(fim, "contextX", (float)view.x);
    renderer->SetUniformFloat(fim, "contextY", (float)(height - (view.y + view.height)));
    renderer->SetUniformFloat2(fim, "cameraClip", depthParamNear, depthParamFar);
    renderer->SetUniformFloat2(fim, "hora", g_campo.Nova() ? g_campo.noite : -1.0f, g_campo.poente);
    if (chove) { const Matrix4 m = viewMatrix.GetInverse(); const float ty = tan(buffer.cameraFOV * 0.5f * 3.14159265f / 180.0f), tx = ty * view.width / (view.height * 1.0f); MandaChuva(renderer, fim, g_campo.noite);
      renderer->SetUniformFloat3(fim, "olhaLado", m.elements[0] * tx, m.elements[4] * tx, m.elements[8] * tx); renderer->SetUniformFloat3(fim, "olhaCima", m.elements[1] * ty, m.elements[5] * ty, m.elements[9] * ty); renderer->SetUniformFloat3(fim, "olhaFrente", -m.elements[2], -m.elements[6], -m.elements[10]); }
    renderer->SetUniformFloat(fim, "comprime", g_campo.Nova() ? 0.42f : 1.0f);
    renderer->SetUniformFloat(fim, "fogScale", 0.8f - NormalizedClamp(buffer.cameraFOV, 20, 100) * 0.6f);

    renderer->SetViewport(view.x, height - (view.y + view.height), view.width, view.height);

    renderer->SetTextureUnit(2);
    renderer->BindTexture(view.gBuffer_DepthTexID);
    renderer->SetTextureUnit(1);
    renderer->BindTexture(view.accumBuffer_ModifierTexID);
    renderer->SetTextureUnit(0);
    renderer->BindTexture(view.accumBuffer_AccumTexID);

    renderer->SetDepthTesting(false);
    renderer->SetDepthMask(false);

    renderer->SetFramebufferGammaCorrection(true);
    renderer->RenderOverlay2D();
    renderer->SetFramebufferGammaCorrection(false);
    postMs = std::chrono::duration<float, std::milli>(std::chrono::steady_clock::now() - postStart).count();

    renderer->SetTextureUnit(2);
    renderer->BindTexture(0);
    renderer->SetTextureUnit(1);
    renderer->BindTexture(0);
    renderer->SetTextureUnit(0);
    renderer->BindTexture(0);


    // too slow
    //renderer->HDRCaptureOverallBrightness();

    // back to the context viewport
    renderer->UseShader("");

    targets.push_back(e_TargetAttachment_Back);
    renderer->SetRenderTargets(targets);
    targets.clear();

    renderer->SetViewport(0, 0, width, height);

    buffer.visibleGeometry.clear();
    buffer.visibleLights.clear();
    buffer.skyboxes.clear();

    float totalRenderMs = std::chrono::duration<float, std::milli>(std::chrono::steady_clock::now() - renderStart).count();
    PerformanceProfiler::GetInstance().RecordRenderTimes(totalRenderMs, geomMs, ambMs, lightMs, postMs, 0.0f);

    return true;
  }


  bool Renderer3DMessage_RenderShadowMap::Execute(void *caller) {
    Renderer3D *renderer = static_cast<Renderer3D*>(caller);

    // SORTING update: because we pass a const reference, we need to sort vertexbuffers in graphics_light (or wherever we invoke this)

    // disabled because it's slower to sort (vector) than to switch vertexbuffers
    //std::sort(map.visibleGeometry.begin(), map.visibleGeometry.end(), R3DM_SortVertexBufferQueueEntries);
    //std::sort(map.visibleGeometry.begin(), map.visibleGeometry.end(), SortVertexBufferQueueEntries);

    // sorting a list however might be ok. needs to be tested in a situation with lots of different id's
    //map.visibleGeometry.sort(R3DM_SortVertexBufferQueueEntries);

    renderer->UseShader("zphase");

    //renderer->SetOrtho(-30, 30, -30, 30, 90, 110);
    //renderer->SetFOV(40);
    //renderer->SetPerspective(1.0, 90.0, 110.0);

    renderer->BindFrameBuffer(map.frameBufferID);

    int shadowW, shadowH;
    map.texture->GetResource()->GetSize(shadowW, shadowH);
    renderer->SetViewport(0, 0, shadowW, shadowH);

    renderer->SetDepthMask(true); // sem isto a limpeza nao apaga nada e a sombra antiga fica
    renderer->ClearBuffer(Vector3(0, 0, 0), true, false);

    renderer->SetMatrix("projectionMatrix", map.lightProjectionMatrix);
    renderer->SetMatrix("viewMatrix", map.lightViewMatrix);

    std::vector<e_TargetAttachment> targets;
    targets.push_back(e_TargetAttachment_None);
    renderer->SetRenderTargets(targets);
    targets.clear();

    renderer->SetCullingMode(g_cidade.ligada ? e_CullingMode_Off : e_CullingMode_Front);
    renderer->SetBlendingMode(e_BlendingMode_Off);
    renderer->SetDepthFunction(e_DepthFunction_Less);
    renderer->SetDepthTesting(true);
    renderer->SetDepthMask(true);

    if (g_cidade.ligada) {
      std::deque<VertexBufferQueueEntry> perto;
      for (const VertexBufferQueueEntry &e : map.visibleGeometry) if (e.vertexBufferIndices.empty() || e.vertexBufferIndices.front().material.self_illumination.coords[2] < 0.5f) perto.push_back(e);
      renderer->RenderVertexBuffer(perto, e_RenderMode_GeometryOnly);
    } else {
      renderer->RenderVertexBuffer(map.visibleGeometry, e_RenderMode_GeometryOnly);
    }

    renderer->BindFrameBuffer(0);
    renderer->UseShader("");

    targets.push_back(e_TargetAttachment_Back);
    renderer->SetRenderTargets(targets);
    targets.clear();

    // restore context viewport
    int width, height, bpp;
    renderer->GetContextSize(width, height, bpp);
    renderer->SetViewport(0, 0, width, height);
    //renderer->SetPerspective(width / (height * 1.0));

    renderer->SetCullingMode(e_CullingMode_Back);

    return true;
  }

  bool Renderer3DMessage_CreateFrameBuffer::Execute(void *caller) {

    Renderer3D *renderer = static_cast<Renderer3D*>(caller);

    frameBufferID = renderer->CreateFrameBuffer();
    renderer->BindFrameBuffer(frameBufferID);

    // texture buffers
    if (target1 != e_TargetAttachment_None) renderer->SetFrameBufferTexture2D(target1, texID1);
    if (target2 != e_TargetAttachment_None) renderer->SetFrameBufferTexture2D(target2, texID2);
    if (target3 != e_TargetAttachment_None) renderer->SetFrameBufferTexture2D(target3, texID3);
    if (target4 != e_TargetAttachment_None) renderer->SetFrameBufferTexture2D(target4, texID4);
    if (target5 != e_TargetAttachment_None) renderer->SetFrameBufferTexture2D(target5, texID5);

    // all draw buffers must specify attachment points that have images attached. so to be sure, select none
    std::vector<e_TargetAttachment> targets;
    targets.push_back(e_TargetAttachment_None);
    renderer->SetRenderTargets(targets);
    targets.clear();

    if (!renderer->CheckFrameBufferStatus()) Log(e_FatalError, "Renderer3DMessage_CreateFrameBuffer", "Execute", "Could not create framebuffer");

    renderer->BindFrameBuffer(0);

    targets.push_back(e_TargetAttachment_Back);
    renderer->SetRenderTargets(targets);
    targets.clear();

    return true;
  }

  bool Renderer3DMessage_DeleteFrameBuffer::Execute(void *caller) {

    Renderer3D *renderer = static_cast<Renderer3D*>(caller);

    renderer->BindFrameBuffer(frameBufferID);
    if (target1 != e_TargetAttachment_None) renderer->SetFrameBufferTexture2D(target1, 0);
    if (target2 != e_TargetAttachment_None) renderer->SetFrameBufferTexture2D(target2, 0);
    if (target3 != e_TargetAttachment_None) renderer->SetFrameBufferTexture2D(target3, 0);
    if (target4 != e_TargetAttachment_None) renderer->SetFrameBufferTexture2D(target4, 0);
    if (target5 != e_TargetAttachment_None) renderer->SetFrameBufferTexture2D(target5, 0);
    renderer->DeleteFrameBuffer(frameBufferID);

    return true;
  }

}
