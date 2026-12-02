
import { useEffect, useState } from "react";
import HydrationAvatar3D from "./HydrationAvatar3D";

type HydrationState = "parched" | "neutral" | "well_hydrated";

type Props = {
  state: HydrationState;
};

const dialogue: Record<HydrationState, string[]> = {
  parched: [
    "I'm sooo thirsty... 💧",
    "Could we get some water soon?",
    "I could really use a sip!",
    "My energy is running low...",
  ],
  neutral: [
    "I'm doing pretty good!",
    "A little sip would be nice!",
    "We're making progress!",
    "Keep the water flowing!",
  ],
  well_hydrated: [
    "Woohoo! I'm feeling great! 🎉",
    "You're doing amazing!",
    "I'm full of energy!",
    "Hydration goal achieved!",
  ],
};

export default function HydrationCompanion({ state }: Props) {
  const [messageIndex, setMessageIndex] = useState(0);

  useEffect(() => {
    setMessageIndex(0);

    const interval = setInterval(() => {
      setMessageIndex((previous) =>
        (previous + 1) % dialogue[state].length
      );
    }, 5000);

    return () => clearInterval(interval);
  }, [state]);

  return (
    <div className="companion">
      <div className="speech-bubble" key={`${state}-${messageIndex}`}>
        {dialogue[state][messageIndex]}
      </div>

      <HydrationAvatar3D state={state} />

      <h2 className="companion-title">
        {state === "parched"
          ? "Parched"
          : state === "neutral"
          ? "Neutral"
          : "Feeling Good!"}
      </h2>
    </div>
  );
}
