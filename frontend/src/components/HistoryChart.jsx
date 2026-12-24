import {
  CartesianGrid,
  Line,
  LineChart,
  ResponsiveContainer,
  Tooltip,
  XAxis,
  YAxis,
} from 'recharts';
import { Activity, AlertCircle, RefreshCw } from 'lucide-react';
import { formatAxisDate, formatDate, formatRate } from '../utils/currency.js';

const PERIODS = [
  { value: 7, label: '7 дней' },
  { value: 30, label: '30 дней' },
  { value: 90, label: '90 дней' },
];

function ChartTooltip({ active, payload, label }) {
  if (!active || !payload?.length) {
    return null;
  }

  return (
    <div className="chart-tooltip">
      <span>{formatDate(label)}</span>
      <strong>{formatRate(Number(payload[0].value))} ₽</strong>
    </div>
  );
}

function ChartMessage({ icon: Icon, title, description, action }) {
  return (
    <div className="chart-message">
      <span className="chart-message__icon"><Icon size={20} /></span>
      <strong>{title}</strong>
      <span>{description}</span>
      {action}
    </div>
  );
}

export default function HistoryChart({
  currency,
  currencyName,
  period,
  onPeriodChange,
  data,
  loading,
  error,
  onRetry,
}) {
  const firstDate = data.length ? formatAxisDate(data[0].date) : '';
  const lastDate = data.length ? formatAxisDate(data[data.length - 1].date) : '';

  return (
    <section className="panel chart-panel" aria-labelledby="chart-title">
      <div className="panel-heading chart-panel__heading">
        <div className="panel-title-group">
          <span className="panel-icon"><Activity size={18} /></span>
          <div>
            <h2 id="chart-title">Динамика курса</h2>
            <p>{currency} / RUB · {currencyName}</p>
          </div>
        </div>
        <div className="period-switch" role="group" aria-label="Период графика">
          {PERIODS.map((item) => (
            <button
              key={item.value}
              className={period === item.value ? 'period-switch__button is-active' : 'period-switch__button'}
              type="button"
              onClick={() => onPeriodChange(item.value)}
              aria-pressed={period === item.value}
            >
              {item.label}
            </button>
          ))}
        </div>
      </div>

      <div className="chart-content">
        {loading ? (
          <div className="chart-loading" aria-label="Загрузка истории">
            <div className="chart-loading__line" />
            <div className="chart-loading__caption">Загружаем историю курса…</div>
          </div>
        ) : error ? (
          <ChartMessage
            icon={AlertCircle}
            title="Не удалось загрузить историю"
            description={error}
            action={(
              <button className="text-button" type="button" onClick={onRetry}>
                <RefreshCw size={14} /> Повторить
              </button>
            )}
          />
        ) : data.length === 0 ? (
          <ChartMessage
            icon={Activity}
            title="Нет данных за этот период"
            description="Для выбранного диапазона Банк России не вернул точек курса."
          />
        ) : (
          <>
            <div className="chart-canvas">
              <ResponsiveContainer width="100%" height="100%">
                <LineChart
                  data={data}
                  margin={{ top: 12, right: 12, bottom: 2, left: 0 }}
                >
                  <CartesianGrid
                    vertical={false}
                    stroke="#edf0f3"
                    strokeDasharray="3 5"
                  />
                  <XAxis
                    dataKey="date"
                    tickFormatter={formatAxisDate}
                    tick={{ fill: '#9299a5', fontSize: 11 }}
                    tickLine={false}
                    axisLine={false}
                    minTickGap={28}
                    dy={10}
                  />
                  <YAxis
                    domain={['auto', 'auto']}
                    tickFormatter={(value) => formatRate(Number(value))}
                    tick={{ fill: '#9299a5', fontSize: 11 }}
                    tickLine={false}
                    axisLine={false}
                    width={66}
                    tickCount={5}
                  />
                  <Tooltip
                    content={<ChartTooltip />}
                    cursor={{ stroke: '#cbd3df', strokeDasharray: '4 4' }}
                  />
                  <Line
                    type="monotone"
                    dataKey="rate"
                    stroke="#376ae6"
                    strokeWidth={2.4}
                    dot={data.length === 1 ? { r: 3, fill: '#376ae6', strokeWidth: 0 } : false}
                    activeDot={{ r: 5, fill: '#376ae6', stroke: '#ffffff', strokeWidth: 2 }}
                    isAnimationActive={false}
                  />
                </LineChart>
              </ResponsiveContainer>
            </div>
            <div className="chart-footer">
              <span>{firstDate}</span>
              <span className="chart-footer__period">{data.length} точек · {period} дней</span>
              <span>{lastDate}</span>
            </div>
          </>
        )}
      </div>
    </section>
  );
}