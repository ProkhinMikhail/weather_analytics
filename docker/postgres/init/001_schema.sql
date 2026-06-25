CREATE EXTENSION IF NOT EXISTS "uuid-ossp";

CREATE TABLE stations (
    id              SERIAL PRIMARY KEY,
    name            VARCHAR(120) NOT NULL,
    city            VARCHAR(120) NOT NULL,
    country         VARCHAR(80),
    latitude        NUMERIC(8,5) NOT NULL,
    longitude       NUMERIC(8,5) NOT NULL,
    source          VARCHAR(40) NOT NULL,
    created_at      TIMESTAMPTZ NOT NULL DEFAULT now(),
    UNIQUE (city, source)
);

CREATE TABLE weather_observations (
    id                  BIGSERIAL PRIMARY KEY,
    station_id          INTEGER NOT NULL REFERENCES stations(id) ON DELETE CASCADE,
    observed_at         TIMESTAMPTZ NOT NULL,
    temperature_c       NUMERIC(5,2),
    humidity_pct        NUMERIC(5,2),
    pressure_hpa        NUMERIC(6,2),
    wind_speed_ms       NUMERIC(5,2),
    precipitation_mm    NUMERIC(6,2),
    cloud_cover_pct     NUMERIC(5,2),
    source              VARCHAR(40) NOT NULL,
    loaded_at           TIMESTAMPTZ NOT NULL DEFAULT now(),
    UNIQUE (station_id, observed_at, source)
);

CREATE INDEX idx_observations_station_time
    ON weather_observations (station_id, observed_at);

CREATE INDEX idx_observations_time
    ON weather_observations (observed_at);

CREATE TYPE period_type_enum AS ENUM ('day', 'month', 'year');

CREATE TABLE weather_aggregates (
    id                  BIGSERIAL PRIMARY KEY,
    station_id          INTEGER NOT NULL REFERENCES stations(id) ON DELETE CASCADE,
    period_type         period_type_enum NOT NULL,
    period_start        DATE NOT NULL,
    avg_temp            NUMERIC(5,2),
    min_temp            NUMERIC(5,2),
    max_temp            NUMERIC(5,2),
    total_precip_mm     NUMERIC(8,2),
    avg_humidity_pct    NUMERIC(5,2),
    avg_pressure_hpa    NUMERIC(6,2),
    avg_wind_speed_ms   NUMERIC(5,2),
    computed_at         TIMESTAMPTZ NOT NULL DEFAULT now(),
    UNIQUE (station_id, period_type, period_start)
);

CREATE INDEX idx_aggregates_station_period
    ON weather_aggregates (station_id, period_type, period_start);

CREATE TYPE anomaly_metric_enum AS ENUM (
    'temperature', 'humidity', 'pressure', 'wind_speed', 'precipitation', 'cloud_cover'
);

CREATE TABLE anomalies (
    id                  BIGSERIAL PRIMARY KEY,
    station_id          INTEGER NOT NULL REFERENCES stations(id) ON DELETE CASCADE,
    observed_at         TIMESTAMPTZ NOT NULL,
    metric              anomaly_metric_enum NOT NULL,
    value               NUMERIC(8,2) NOT NULL,
    expected_value      NUMERIC(8,2),
    deviation           NUMERIC(8,2),             -- например, в σ
    anomaly_type        VARCHAR(60),              -- 'spike_high', 'spike_low', 'dry_spell' и т.д.
    detection_method     VARCHAR(60),              -- 'zscore', 'moving_avg_threshold' и т.д.
    detected_at         TIMESTAMPTZ NOT NULL DEFAULT now()
);

CREATE INDEX idx_anomalies_station_time
    ON anomalies (station_id, observed_at);

CREATE TABLE forecasts (
    id                  BIGSERIAL PRIMARY KEY,
    station_id          INTEGER NOT NULL REFERENCES stations(id) ON DELETE CASCADE,
    target_date         DATE NOT NULL,
    metric              VARCHAR(40) NOT NULL,
    predicted_value     NUMERIC(8,2) NOT NULL,
    predicted_value_min NUMERIC(8,2),
    predicted_value_max NUMERIC(8,2),
    model_name          VARCHAR(60) NOT NULL,      -- 'moving_average', 'linear_regression' и т.д.
    created_at          TIMESTAMPTZ NOT NULL DEFAULT now(),
    UNIQUE (station_id, target_date, metric, model_name)
);

CREATE INDEX idx_forecasts_station_date
    ON forecasts (station_id, target_date);

CREATE TABLE etl_log (
    id              BIGSERIAL PRIMARY KEY,
    run_id          UUID NOT NULL DEFAULT uuid_generate_v4(),
    source          VARCHAR(40) NOT NULL,
    station_id      INTEGER REFERENCES stations(id) ON DELETE SET NULL,
    status          VARCHAR(20) NOT NULL,          -- 'started', 'success', 'failed'
    message         TEXT,
    rows_loaded     INTEGER DEFAULT 0,
    created_at      TIMESTAMPTZ NOT NULL DEFAULT now()
);

CREATE INDEX idx_etl_log_run_id ON etl_log (run_id);