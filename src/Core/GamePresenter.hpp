#pragma once

#include "../Gameplay/GameSession.hpp"
#include "../Presentation/AttackerFeedback.hpp"
#include "../Presentation/ArrowProjectileSystem.hpp"
#include "../Audio/AudioSystem.hpp"
#include "../Presentation/GameplayEventPublisher.hpp"
#include "../Presentation/ParticleEffectSystem.hpp"
#include "../Presentation/ResourceDepositFeedback.hpp"
#include "../Presentation/TargetDamageFeedback.hpp"
#include "../Presentation/WorldSnapshot.hpp"
#include "../Presentation/WorldSnapshotRequest.hpp"
#include "../Rendering/RenderScene.hpp"
#include "../Rendering/WorldDebugRenderer.hpp"
#include "../Rendering/WorldRenderer.hpp"
#include "../UI/WorldUiRenderer.hpp"

#include <SFML/Graphics/RenderTarget.hpp>

#include <cstdint>
#include <unordered_set>

// Coordinates the read-only simulation-to-presentation boundary. It builds
// immutable snapshots and owns the presentation-only publisher that fans
// confirmed gameplay facts out to read-model listeners.
class GamePresenter
{
public:
    // Wires the presentation consumers to the publisher once. Both sides share
    // this object's lifetime, so the subscriptions are made in the constructor
    // and reset() only clears runtime state (never re-subscribes).
    GamePresenter();

    void reset();
    [[nodiscard]] bool initialize(Rendering::RenderScene scene);

    void update(
        float dt,
        const Gameplay::GameSession &session);
    void rebuild(const Gameplay::GameSession &session);
    void draw(
        sf::RenderTarget &target,
        float presentationTime,
        const World::GameWorld &world,
        bool showDebug) const;

    [[nodiscard]] int scenePixelWidth(
        const World::GameWorld &world) const;
    [[nodiscard]] int scenePixelHeight(
        const World::GameWorld &world) const;
    [[nodiscard]] const Presentation::WorldSnapshot &snapshot() const;

    // The immutable render scene holds the entity prefabs (including UI
    // controls) that world hit testing consumes.
    [[nodiscard]] const Rendering::RenderScene &scene() const;

    // Lets an external owner (e.g. the application's screen UI) react to
    // confirmed resource deposits without polling the stockpile each frame.
    void subscribeDeposited(
        Presentation::GameplayEventPublisher::DepositedHandler handler);
    void subscribeResourceGranted(
        Presentation::GameplayEventPublisher::ResourceGrantedHandler handler);
    void subscribeDialogue(
        Presentation::GameplayEventPublisher::DialogueHandler handler);
    void subscribeDialogueCompleted(
        Presentation::GameplayEventPublisher::DialogueCompletedHandler handler);
    void subscribeDialogueClosed(
        Presentation::GameplayEventPublisher::DialogueClosedHandler handler);
    void playUiClick();

private:
    [[nodiscard]] static Presentation::WorldSnapshotRequest
    snapshotRequest(const Gameplay::GameSession &session);

    void publishEvents(const Gameplay::GameplayEventBuffer &events) const;

    Presentation::GameplayEventPublisher m_publisher;
    // One subscriber per actor role: the attacker reacts to the mid-swing
    // impact; the target reacts to confirmed damage; audio plays the swing
    // sound; particles react to defeat.
    Presentation::AttackerFeedback m_attackerFeedback;
    Presentation::TargetDamageFeedback m_targetDamageFeedback;
    Presentation::AudioSystem m_audio;
    Presentation::ParticleEffectSystem m_particles;
    Presentation::ArrowProjectileSystem m_arrows;
    Presentation::ResourceDepositFeedback m_resourceDepositFeedback;
    Rendering::WorldRenderer m_renderer;
    Rendering::WorldDebugRenderer m_debugRenderer;
    UI::WorldUiRenderer m_worldUiRenderer;
    Presentation::WorldSnapshot m_snapshot;
    // Reused across periodic prune passes so cooldown reclamation never
    // reallocates a fresh set each time.
    std::unordered_set<std::uint32_t> m_aliveSources;
    std::size_t m_pruneCounter = 0;
};
