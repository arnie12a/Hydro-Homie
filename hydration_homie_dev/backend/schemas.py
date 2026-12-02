
from typing import Literal
from datetime import datetime

from pydantic import (
    BaseModel,
    Field,
    ConfigDict,
    model_validator
)


class HydrationEventCreate(BaseModel):

    event_id: str = Field(
        min_length=1,
        max_length=128
    )

    device_id: str = Field(
        default="hydration-homie-01",
        min_length=1
    )

    event_type: Literal[
        "drink",
        "refill",
        "baseline"
    ]

    amount_ml: float = Field(ge=0, le=900)

    previous_volume_ml: float = Field(
        ge=0, le=900
    )

    current_volume_ml: float = Field(
        ge=0, le=900
    )

    simulated: bool = True

    @model_validator(mode="after")
    def validate_event(self):

        difference = (
            self.previous_volume_ml
            - self.current_volume_ml
        )

        if self.event_type == "baseline":
            expected = 0

        elif self.event_type == "drink":
            if difference <= 0:
                raise ValueError(
                    "Drink must decrease volume"
                )

            expected = difference

        else:
            if difference >= 0:
                raise ValueError(
                    "Refill must increase volume"
                )

            expected = -difference

        if abs(self.amount_ml - expected) > 0.5:
            raise ValueError(
                "Amount does not match volume change"
            )

        return self


class HydrationEventResponse(HydrationEventCreate):

    id: int
    timestamp: datetime

    model_config = ConfigDict(
        from_attributes=True
    )
