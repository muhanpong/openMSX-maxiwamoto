#ifndef MSXMIXER_HH
#define MSXMIXER_HH

#include "DynamicClock.hh"
#include "EmuTime.hh"
#include "InfoTopic.hh"
#include "Mixer.hh"
#include "Schedulable.hh"
#include "SoundThread.hh"

#include "Observer.hh"
#include "Subject.hh"
#include "dynarray.hh"

#include <memory>
#include <span>
#include <vector>

namespace openmsx {

class SoundDevice;
class Mixer;
class MSXMotherBoard;
class MSXCommandController;
class GlobalSettings;
class SpeedManager;
class ThrottleManager;
class IntegerSetting;
class StringSetting;
class BooleanSetting;
class Setting;
class AviRecorder;

/** Observers get notified when a sound device is added (registerSound()) or
  * removed (unregisterSound()). Usually this happens in the constructor or the
  * destructor of the device.
  */
using SoundDeviceSubject  = Subject <MSXMixer, SoundDevice& /*device*/, bool /*added*/>;
using SoundDeviceObserver = Observer<MSXMixer, SoundDevice& /*device*/, bool /*added*/>;

class MSXMixer final : public SoundDeviceSubject
                     , private Schedulable, private Observer<Setting>
                     , private Observer<SpeedManager>
                     , private Observer<ThrottleManager>
{
public:
	// See SoundDevice::getAmplificationFactor()
	// and MSXMixer::updateVolumeParams()
	static constexpr int AMP_BITS = 9;

	struct SoundDeviceInfo {
		explicit SoundDeviceInfo(unsigned numChannels);

		SoundDevice* device = nullptr;
		std::unique_ptr<IntegerSetting> volumeSetting;
		std::unique_ptr<IntegerSetting> balanceSetting;
		struct ChannelSettings {
			std::unique_ptr<StringSetting> record;
			std::unique_ptr<BooleanSetting> mute;
		};
		dynarray<ChannelSettings> channelSettings;
		float defaultVolume = 0.f;
		float left1 = 0.f, right1 = 0.f, left2 = 0.f, right2 = 0.f;
	};

public:
	MSXMixer(Mixer& mixer, MSXMotherBoard& motherBoard,
	         GlobalSettings& globalSettings);
	MSXMixer(const MSXMixer&) = delete;
	MSXMixer(MSXMixer&&) = delete;
	MSXMixer& operator=(const MSXMixer&) = delete;
	MSXMixer& operator=(MSXMixer&&) = delete;
	~MSXMixer();

	/**
	 * Use this method to register a given SoundDevice.
	 *
	 * While registering, the device its setSampleRate() method is
	 * called (see SoundDevice for more info).
	 * After registration the device its updateBuffer() method is
	 * 'regularly' called (see SoundDevice for more info).
	 */
	void registerSound(SoundDevice& device, float volume,
	                   int balance, unsigned numChannels);

	/**
	 * Every SoundDevice must unregister before it is destructed
	 */
	void unregisterSound(SoundDevice& device);

	/**
	 * Use this method to force an 'early' call to all
	 * updateBuffer() methods.
	 */
	void updateStream(EmuTime time);

	// With the 'sound_thread' setting the sound chips do their calculations
	// on another thread. Then updateStream() doesn't calculate anything, it
	// only posts that work. From there on the state of a chip that's needed
	// to generate sound belongs to that thread. To access it:
	//  - post() the operation, then it's executed at the right moment
	//    between the calculations, or
	//  - call drain() first, that waits till all calculations are done.
	// Without the thread post() directly executes and drain() does nothing.

	/** Execute an operation after the already posted calculations. */
	template<typename F> void post(F f)
	{
		if (threadActive && !SoundThread::isCurrent()) {
			soundThread->post(f);
		} else {
			f();
		}
	}

	/** Wait till all posted calculations and operations are done. */
	void drain() const
	{
		if (threadActive && !SoundThread::isCurrent()) soundThread->drain();
	}

	/** Decide (again) whether the sound thread can be used. Must be called
	  * when the result of SoundDevice::supportsSoundThread() changes.
	  */
	void updateThreading();

	/**
	 * Used by SoundDevice::setSoftwareVolume()
	 */
	void updateSoftwareVolume(SoundDevice& device);

	/** Returns the ratio of EmuTime-speed per realtime-speed.
	 * In other words how many times faster EmuTime goes compared to
	 * realtime. This depends on the 'speed' setting but also on whether
	 * we're recording or not (in case of recording we want to generate
	 * sound as if realtime and EmuTime go at the same speed.
	 */
	[[nodiscard]] double getEffectiveSpeed() const;

	/** If we're recording, we want to emulate sound at 100% EmuTime speed.
	 * See also getEffectiveSpeed().
	 */
	void setSynchronousMode(bool synchronous);
	[[nodiscard]] bool isSynchronousMode() const { return synchronousCounter != 0; }

	/** TODO
	 * This methods (un)mute the sound.
	 * These methods may be called multiple times, as long as
	 * you never call unmute() more than mute()
	 */
	void mute();
	void unmute();

	/** Does anything listen to the generated samples? When not, devices
	 * can omit the calculations that only affect those samples (they must
	 * still update their internal state).
	 */
	[[nodiscard]] bool isOutputUsed() const {
		return (muteCount == 0) || recorder;
	}

	/** While set, sound chips whose synthesis can't be observed by the
	 * emulated machine stand still, see SoundDevice::isSynthesisOptional().
	 * Used to quickly show some moment in the past (see ReverseManager).
	 * Afterwards those chips are no longer in the correct state, so the
	 * machine must not be used to continue emulation with sound.
	 */
	void setSkipSynthesis(bool skip) { drain(); skipSynthesis = skip; }
	[[nodiscard]] bool isSkipSynthesis() const { return skipSynthesis; }

	// Called by Mixer or SoundDriver

	/** Set new fragment size and sample frequency.
	 * A fragment size of zero means the Mixer is muted.
	 */
	void setMixerParams(unsigned fragmentSize, unsigned sampleRate);

	/** Clock that ticks at the exact moment(s) in time that a host sample
	  * should be generated. The current time of this clock is the time of
	  * the last generated sample. The rate of this clock is the same as
	  * the host sample rate.
	  * Note that this rate is not the same as the frequency set with the
	  * 'frequency' setting. Either because the sound driver can't handle
	  * the requested speed or because the 'speed' setting is different
	  * from 100.
	  */
	[[nodiscard]] const DynamicClock& getHostSampleClock() const { return prevTime; }

	// Called by AviRecorder
	[[nodiscard]] bool needStereoRecording() const;
	void setRecorder(AviRecorder* recorder);

	// Returns the nominal host sample rate (not adjusted for speed setting)
	[[nodiscard]] unsigned getSampleRate() const { return hostSampleRate; }

	[[nodiscard]] SoundDevice* findDevice(std::string_view name) const;
	[[nodiscard]] const SoundDeviceInfo* findDeviceInfo(std::string_view name) const;
	[[nodiscard]] const auto& getDeviceInfos() const { return infos; }

	void reInit();

private:
	void updateVolumeParams(SoundDeviceInfo& info) const;
	void updateMasterVolume();
	void reschedule();
	void reschedule2();
	void render(unsigned count, EmuTime time);
	void generate(std::span<StereoFloat> output, EmuTime time);

	// Schedulable
	void executeUntil(EmuTime time) override;

	// Observer<Setting>
	void update(const Setting& setting) noexcept override;
	// Observer<SpeedManager>
	void update(const SpeedManager& speedManager) noexcept override;
	// Observer<ThrottleManager>
	void update(const ThrottleManager& throttleManager) noexcept override;

	void changeRecordSetting(const Setting& setting);
	void changeMuteSetting(const Setting& setting);

private:
	unsigned fragmentSize = 0;
	unsigned hostSampleRate = 44100; // requested freq by sound driver,
	                                 // not compensated for speed

	std::vector<SoundDeviceInfo> infos;

	Mixer& mixer;
	MSXMotherBoard& motherBoard;
	MSXCommandController& commandController;

	IntegerSetting& masterVolume;
	SpeedManager& speedManager;
	ThrottleManager& throttleManager;

	DynamicClock prevTime; // owned by the sound thread (when active)
	DynamicClock postedTime; // same, but includes the not yet executed work

	std::unique_ptr<SoundThread> soundThread;
	bool threadActive = false;
	unsigned samplesSinceKick = 0;

	struct SoundDeviceInfoTopic final : InfoTopic {
		explicit SoundDeviceInfoTopic(InfoCommand& machineInfoCommand);
		void execute(std::span<const TclObject> tokens,
			     TclObject& result) const override;
		[[nodiscard]] std::string help(std::span<const TclObject> tokens) const override;
		void tabCompletion(std::vector<std::string>& tokens) const override;
	} soundDeviceInfo;

	AviRecorder* recorder = nullptr;
	unsigned synchronousCounter = 0;

	unsigned muteCount = 1; // start muted
	bool skipSynthesis = false;
	float tl0, tr0; // internal DC-filter state
};

} // namespace openmsx

#endif
