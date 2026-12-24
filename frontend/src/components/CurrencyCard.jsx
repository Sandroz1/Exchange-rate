import { ArrowDownRight, ArrowUpRight, Minus } from 'lucide-react';
import { formatChange, formatRate } from '../utils/currency.js';

export default function CurrencyCard({ currency, selected, onSelect }) {
  const change = Number(currency.change);
  const direction = change > 0.005 ? 'positive' : change < -0.005 ? 'negative' : 'neutral';
  const ChangeIcon = direction === 'positive'
    ? ArrowUpRight
    : direction === 'negative'
      ? ArrowDownRight
      : Minus;

  return (
    <button
      className={'currency-card' + (selected ? ' currency-card--selected' : '')}
      type="button"
      onClick={onSelect}
      aria-pressed={selected}
    >
      <span className="currency-card__top">
        <span className="currency-code">{currency.code}</span>
        <span className="currency-card__name">{currency.name}</span>
      </span>
      <span className="currency-card__rate">
        {formatRate(Number(currency.rate))}
        <span> ₽</span>
      </span>
      <span className={'change-value change-value--' + direction}>
        <ChangeIcon size={15} strokeWidth={2.2} />
        {formatChange(change)}
        <span className="change-value__caption">к предыдущему курсу</span>
      </span>
    </button>
  );
}