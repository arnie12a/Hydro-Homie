
from datetime import datetime, timedelta, timezone
from zoneinfo import ZoneInfo

from fastapi import FastAPI, Depends, HTTPException
from fastapi.middleware.cors import CORSMiddleware

from sqlalchemy.orm import Session
from sqlalchemy.exc import IntegrityError

from database import engine, get_db
from models import Base, HydrationEvent
from schemas import (
    HydrationEventCreate,
    HydrationEventResponse
)

Base.metadata.create_all(bind=engine)

app = FastAPI(
    title="Hydration Homie API",
    version="1.0.0"
)

DAILY_GOAL_ML = 2000
MAX_VOLUME_ML = 900

LOCAL_TIMEZONE = ZoneInfo("America/Denver")

# Allow the local React development server
app.add_middleware(
    CORSMiddleware,
    allow_origins=[
        "http://localhost:5173",
        "http://127.0.0.1:5173"
    ],
    allow_methods=["*"],
    allow_headers=["*"]
)


# ==========================================
# HELPER FUNCTIONS
# ==========================================

def get_day_bounds(day):

    local_start = datetime.combine(
        day,
        datetime.min.time(),
        tzinfo=LOCAL_TIMEZONE
    )

    local_end = datetime.combine(
        day + timedelta(days=1),
        datetime.min.time(),
        tzinfo=LOCAL_TIMEZONE
    )

    return (
        local_start.astimezone(
            timezone.utc
        ).replace(tzinfo=None),

        local_end.astimezone(
            timezone.utc
        ).replace(tzinfo=None)
    )


def get_avatar_state(total_consumed):

    progress = (
        total_consumed / DAILY_GOAL_ML
    ) * 100

    if progress < 30:
        return "parched"

    if progress < 75:
        return "neutral"

    return "well_hydrated"


# ==========================================
# HEALTH CHECK
# ==========================================

@app.get("/")
def root():

    return {
        "message": "Hydration Homie API running"
    }


# ==========================================
# CREATE HYDRATION EVENT
# ==========================================

@app.post(
    "/hydration/events",
    response_model=HydrationEventResponse
)
def create_event(
    event: HydrationEventCreate,
    db: Session = Depends(get_db)
):

    existing = db.query(
        HydrationEvent
    ).filter(
        HydrationEvent.event_id == event.event_id
    ).first()

    if existing:
        if any(
            getattr(existing, key) != value
            for key, value in event.model_dump().items()
        ):
            raise HTTPException(
                status_code=409,
                detail="Event ID already used"
            )

        return existing

    new_event = HydrationEvent(
        **event.model_dump()
    )

    db.add(new_event)

    try:
        db.commit()

    except IntegrityError:
        db.rollback()

        existing = db.query(
            HydrationEvent
        ).filter(
            HydrationEvent.event_id == event.event_id
        ).first()

        if existing and all(
            getattr(existing, key) == value
            for key, value in event.model_dump().items()
        ):
            return existing

        raise HTTPException(
            status_code=409,
            detail="Conflicting event"
        )

    db.refresh(new_event)

    return new_event


# ==========================================
# GET EVENT HISTORY
# ==========================================

@app.get(
    "/hydration/events",
    response_model=list[HydrationEventResponse]
)
def get_events(
    device_id: str = "hydration-homie-01",
    simulated: bool = True,
    db: Session = Depends(get_db)
):

    return db.query(
        HydrationEvent
    ).filter(
        HydrationEvent.device_id == device_id,
        HydrationEvent.simulated == simulated
    ).order_by(
        HydrationEvent.timestamp.desc(),
        HydrationEvent.id.desc()
    ).all()


# ==========================================
# GET TODAY'S HYDRATION STATISTICS
# ==========================================

@app.get("/hydration/today")
def get_today(
    device_id: str = "hydration-homie-01",
    simulated: bool = True,
    db: Session = Depends(get_db)
):

    today = datetime.now(
        LOCAL_TIMEZONE
    ).date()

    start, end = get_day_bounds(today)

    base_query = db.query(
        HydrationEvent
    ).filter(
        HydrationEvent.device_id == device_id,
        HydrationEvent.simulated == simulated
    )

    events = base_query.filter(
        HydrationEvent.timestamp >= start,
        HydrationEvent.timestamp < end
    ).all()

    drinks = [
        e for e in events
        if e.event_type == "drink"
    ]

    refills = [
        e for e in events
        if e.event_type == "refill"
    ]

    total_consumed = sum(
        e.amount_ml for e in drinks
    )

    total_refilled = sum(
        e.amount_ml for e in refills
    )

    latest_event = base_query.order_by(
        HydrationEvent.timestamp.desc(),
        HydrationEvent.id.desc()
    ).first()

    current_volume = (
        latest_event.current_volume_ml
        if latest_event
        else None
    )

    progress = (
        total_consumed / DAILY_GOAL_ML
    ) * 100

    return {
        "date": today.isoformat(),
        "device_id": device_id,
        "simulated": simulated,
        "total_consumed_ml": total_consumed,
        "total_refilled_ml": total_refilled,
        "current_volume_ml": current_volume,
        "drink_count": len(drinks),
        "refill_count": len(refills),
        "daily_goal_ml": DAILY_GOAL_ML,
        "progress_percent": round(progress, 1),
        "avatar_state": get_avatar_state(
            total_consumed
        )
    }


# ==========================================
# GET WEEKLY HYDRATION HISTORY
# ==========================================

@app.get("/hydration/history")
def get_history(
    device_id: str = "hydration-homie-01",
    simulated: bool = True,
    db: Session = Depends(get_db)
):

    today = datetime.now(
        LOCAL_TIMEZONE
    ).date()

    history = []

    for i in range(6, -1, -1):

        day = today - timedelta(days=i)

        start, end = get_day_bounds(day)

        events = db.query(
            HydrationEvent
        ).filter(
            HydrationEvent.device_id == device_id,
            HydrationEvent.simulated == simulated,
            HydrationEvent.event_type == "drink",
            HydrationEvent.timestamp >= start,
            HydrationEvent.timestamp < end
        ).all()

        total = sum(
            event.amount_ml for event in events
        )

        history.append({
            "date": day.isoformat(),
            "day": day.strftime("%a"),
            "total_consumed_ml": total,
            "daily_goal_ml": DAILY_GOAL_ML
        })

    return history
