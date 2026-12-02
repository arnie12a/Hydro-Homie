
from datetime import datetime, timezone

from sqlalchemy import (
    Column,
    Integer,
    String,
    Float,
    Boolean,
    DateTime
)

from database import Base


class HydrationEvent(Base):
    __tablename__ = "hydration_events"

    id = Column(
        Integer,
        primary_key=True,
        index=True
    )

    event_id = Column(
        String,
        unique=True,
        nullable=False
    )

    device_id = Column(
        String,
        nullable=False,
        index=True
    )

    event_type = Column(
        String,
        nullable=False
    )

    amount_ml = Column(
        Float,
        nullable=False
    )

    previous_volume_ml = Column(
        Float,
        nullable=False
    )

    current_volume_ml = Column(
        Float,
        nullable=False
    )

    simulated = Column(
        Boolean,
        default=True,
        nullable=False
    )

    timestamp = Column(
        DateTime,
        default=lambda: datetime.now(
            timezone.utc
        ).replace(tzinfo=None),
        nullable=False,
        index=True
    )
