
import { useEffect, useMemo, useState } from "react";

import {
  BarChart,
  Bar,
  XAxis,
  YAxis,
  Tooltip,
  ResponsiveContainer,
  CartesianGrid,
} from "recharts";

import {
  Droplets,
  RefreshCw,
  Activity,
  Target,
  Wifi,
} from "lucide-react";

import HydrationCompanion from "./components/HydrationCompanion";

import "./App.css";

// =====================================
// TYPES
// =====================================

type HydrationState =
  | "parched"
  | "neutral"
  | "well_hydrated";

type Summary = {
  date: string;
  total_consumed_ml: number;
  total_refilled_ml: number;
  drink_count: number;
  daily_goal_ml: number;
  progress_percent: number;
  avatar: HydrationState;
};

type HydrationEvent = {
  id: number;
  event_id: string;
  device_id: string;
  event_type: "drink" | "refill";
  amount_ml: number;
  timestamp: string;
};

type HistoryPoint = {
  date: string;
  consumed_ml: number;
};

const TIMEZONE = "America/Denver";

// =====================================
// HELPERS
// =====================================

function getLocalDate(timestamp: string): string {
  const parts = new Intl.DateTimeFormat("en-US", {
    timeZone: TIMEZONE,
    year: "numeric",
    month: "2-digit",
    day: "2-digit",
  }).formatToParts(new Date(timestamp));

  const get = (type: string) =>
    parts.find((part) => part.type === type)?.value ?? "";

  return `${get("year")}-${get("month")}-${get("day")}`;
}

function getLocalHour(timestamp: string): number {
  return Number(
    new Intl.DateTimeFormat("en-US", {
      timeZone: TIMEZONE,
      hour: "numeric",
      hourCycle: "h23",
    }).format(new Date(timestamp))
  );
}

function formatTime(timestamp: string): string {
  return new Date(timestamp).toLocaleString("en-US", {
    timeZone: TIMEZONE,
    month: "short",
    day: "numeric",
    hour: "numeric",
    minute: "2-digit",
  });
}

// =====================================
// APP
// =====================================

export default function App() {
  const [summary, setSummary] = useState<Summary | null>(
    null
  );

  const [events, setEvents] = useState<HydrationEvent[]>(
    []
  );

  const [history, setHistory] = useState<HistoryPoint[]>(
    []
  );

  const [period, setPeriod] = useState<"today" | "week">(
    "today"
  );

  const [loading, setLoading] = useState(true);
  const [error, setError] = useState("");

  // =====================================
  // FETCH BACKEND DATA
  // =====================================

  useEffect(() => {
    let active = true;

    async function fetchData() {
      try {
        const responses = await Promise.all([
          fetch("/api/summary"),
          fetch("/api/events?limit=1000"),
          fetch("/api/history?days=7"),
        ]);

        if (responses.some((response) => !response.ok)) {
          throw new Error("Failed to fetch hydration data");
        }

        const [summaryData, eventsData, historyData] =
          await Promise.all(
            responses.map((response) => response.json())
          );

        if (!active) return;

        setSummary(summaryData);
        setEvents(eventsData);
        setHistory(historyData);
        setError("");
      } catch (err) {
        console.error(err);

        if (active) {
          setError(
            "Unable to connect to Hydration Homie API."
          );
        }
      } finally {
        if (active) {
          setLoading(false);
        }
      }
    }

    fetchData();

    const interval = setInterval(fetchData, 5000);

    return () => {
      active = false;
      clearInterval(interval);
    };
  }, []);

  // =====================================
  // CHART DATA
  // =====================================

  const todayDrinks = useMemo(() => {
    if (!summary) return [];

    return events.filter(
      (event) =>
        event.event_type === "drink" &&
        getLocalDate(event.timestamp) === summary.date
    );
  }, [events, summary]);

  const hourlyData = useMemo(() => {
    return Array.from({ length: 24 }, (_, hour) => {
      const consumed = todayDrinks
        .filter(
          (event) =>
            getLocalHour(event.timestamp) === hour
        )
        .reduce(
          (total, event) => total + event.amount_ml,
          0
        );

      return {
        label: `${hour}:00`,
        consumed_ml: consumed,
      };
    });
  }, [todayDrinks]);

  const weeklyData = useMemo(() => {
    return history.map((point) => ({
      label: point.date.slice(5),
      consumed_ml: point.consumed_ml,
    }));
  }, [history]);

  const chartData =
    period === "today" ? hourlyData : weeklyData;

  // =====================================
  // LOADING
  // =====================================

  if (loading) {
    return (
      <main className="page loading-screen">
        <Droplets size={40} />
        <h2>Loading Hydration Homie...</h2>
      </main>
    );
  }

  // =====================================
  // RENDER
  // =====================================

  return (
    <main className="page">

      {/* HEADER */}

      <header className="header">
        <div className="header-brand">
          <div className="brand-icon">
            <Droplets size={28} />
          </div>

          <div>
            <h1>Hydration Homie</h1>
            <p>Your personal hydration companion</p>
          </div>
        </div>

        <div className="connection-status">
          <Wifi size={16} />
          <span>
            {error ? "Disconnected" : "Connected"}
          </span>
        </div>
      </header>

      {error && (
        <div className="error">
          {error}
        </div>
      )}

      {/* STATISTICS */}

      {summary && (
        <>
          <section className="stats">

            <div className="card stat-card">
              <div className="stat-icon blue">
                <Droplets size={22} />
              </div>

              <p>Today's Consumption</p>

              <h2>
                {summary.total_consumed_ml.toFixed(0)}
                <span className="unit"> mL</span>
              </h2>

              <span>
                Goal: {summary.daily_goal_ml} mL
              </span>
            </div>

            <div className="card stat-card">
              <div className="stat-icon purple">
                <Activity size={22} />
              </div>

              <p>Drinking Events</p>

              <h2>{summary.drink_count}</h2>

              <span>Recorded today</span>
            </div>

            <div className="card stat-card">
              <div className="stat-icon green">
                <RefreshCw size={22} />
              </div>

              <p>Water Refilled</p>

              <h2>
                {summary.total_refilled_ml.toFixed(0)}
                <span className="unit"> mL</span>
              </h2>

              <span>Not counted as consumed</span>
            </div>

          </section>

          {/* ANIMATED 3D COMPANION */}

          <section className="card hydration-card">

            <div className="avatar-panel">

              <HydrationCompanion
                state={summary.avatar}
              />

            </div>

            {/* DAILY PROGRESS */}

            <div className="progress-section">

              <div className="progress-heading">
                <Target size={24} />
                <h3>Daily Hydration Goal</h3>
              </div>

              <div className="progress-numbers">
                <h2>
                  {summary.total_consumed_ml.toFixed(0)}
                  <span> / {summary.daily_goal_ml} mL</span>
                </h2>
              </div>

              <div className="progress-track">
                <div
                  className="progress-fill"
                  style={{
                    width: `${Math.min(
                      summary.progress_percent,
                      100
                    )}%`,
                  }}
                />
              </div>

              <p className="progress-percentage">
                {summary.progress_percent.toFixed(1)}%
                of your daily goal
              </p>

              <div className="hydration-message">
                {summary.avatar === "parched" && (
                  <p>
                    💧 Your Homie is feeling thirsty!
                    Keep working toward your water goal.
                  </p>
                )}

                {summary.avatar === "neutral" && (
                  <p>
                    🌊 Nice progress! Your Homie is
                    starting to feel better.
                  </p>
                )}

                {summary.avatar === "well_hydrated" && (
                  <p>
                    🎉 Amazing! You've reached your
                    daily hydration goal!
                  </p>
                )}
              </div>

            </div>

          </section>
        </>
      )}

      {/* CONSUMPTION CHART */}

      <section className="card">

        <div className="section-header">

          <div>
            <h2>Water Consumption</h2>
            <p>
              Track your drinking habits over time
            </p>
          </div>

          <div className="toggle">

            <button
              className={
                period === "today" ? "selected" : ""
              }
              onClick={() => setPeriod("today")}
            >
              Today
            </button>

            <button
              className={
                period === "week" ? "selected" : ""
              }
              onClick={() => setPeriod("week")}
            >
              Week
            </button>

          </div>

        </div>

        <div className="chart-container">

          <ResponsiveContainer
            width="100%"
            height="100%"
          >

            <BarChart data={chartData}>

              <CartesianGrid
                strokeDasharray="3 3"
                vertical={false}
                stroke="#e2e8f0"
              />

              <XAxis
                dataKey="label"
                fontSize={11}
                tickLine={false}
                axisLine={false}
              />

              <YAxis
                fontSize={11}
                tickLine={false}
                axisLine={false}
              />

              <Tooltip
                formatter={(value) => [
                  `${value} mL`,
                  "Consumed",
                ]}
                contentStyle={{
                  borderRadius: 12,
                  border: "1px solid #e2e8f0",
                }}
              />

              <Bar
                dataKey="consumed_ml"
                fill="#0ea5e9"
                radius={[6, 6, 0, 0]}
              />

            </BarChart>

          </ResponsiveContainer>

        </div>

      </section>

      {/* RECENT ACTIVITY */}

      <section className="card">

        <div className="section-header">
          <div>
            <h2>Recent Activity</h2>
            <p>
              Your latest drinking and refill events
            </p>
          </div>
        </div>

        {events.length === 0 ? (
          <div className="empty-state">
            <Droplets size={32} />
            <p>No hydration events recorded yet.</p>
            <span>
              Run your Python simulator to generate data.
            </span>
          </div>
        ) : (

          <div className="event-list">

            {events.slice(0, 12).map((event) => (

              <div
                className="event"
                key={event.id}
              >

                <div className="event-info">

                  <div
                    className={
                      event.event_type === "drink"
                        ? "event-icon drink"
                        : "event-icon refill"
                    }
                  >
                    {event.event_type === "drink" ? (
                      <Droplets size={20} />
                    ) : (
                      <RefreshCw size={20} />
                    )}
                  </div>

                  <div>
                    <strong>
                      {event.event_type === "drink"
                        ? "Water Consumed"
                        : "Bottle Refilled"}
                    </strong>

                    <small>
                      {formatTime(event.timestamp)}
                    </small>
                  </div>

                </div>

                <strong className="event-amount">
                  +{event.amount_ml.toFixed(0)} mL
                </strong>

              </div>

            ))}

          </div>

        )}

      </section>

      <footer className="footer">
        Hydration Homie · Smart Hydration Tracking
      </footer>

    </main>
  );
}
