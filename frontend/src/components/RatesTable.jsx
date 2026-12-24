import { ArrowDownRight, ArrowUpRight, Minus } from 'lucide-react';
import { formatChange, formatRate } from '../utils/currency.js';

function Change({ value }) {
  const direction = value > 0.005 ? 'positive' : value < -0.005 ? 'negative' : 'neutral';
  const Icon = direction === 'positive'
    ? ArrowUpRight
    : direction === 'negative'
      ? ArrowDownRight
      : Minus;

  return (
    <span className={'table-change table-change--' + direction}>
      <Icon size={14} />
      {formatChange(value)}
    </span>
  );
}

export default function RatesTable({ currencies, selectedCurrency, onSelect }) {
  return (
    <section className="panel rates-panel" aria-labelledby="rates-table-title">
      <div className="panel-heading">
        <div>
          <h2 id="rates-table-title">Все курсы</h2>
          <p>Стоимость одной единицы валюты</p>
        </div>
        <span className="table-unit">RUB</span>
      </div>

      <div className="rates-table-wrap">
        <table className="rates-table">
          <thead>
            <tr>
              <th scope="col">Валюта</th>
              <th scope="col">Курс</th>
              <th scope="col">Изм.</th>
            </tr>
          </thead>
          <tbody>
            {currencies.map((currency) => (
              <tr
                key={currency.code}
                className={selectedCurrency === currency.code ? 'is-selected' : ''}
              >
                <td>
                  <button
                    className="table-currency"
                    type="button"
                    onClick={() => onSelect(currency.code)}
                    aria-label={'Показать график ' + currency.code}
                    aria-pressed={selectedCurrency === currency.code}
                  >
                    <span className="currency-code currency-code--small">{currency.code}</span>
                    <span>{currency.name}</span>
                  </button>
                </td>
                <td className="table-rate">{formatRate(Number(currency.rate))} ₽</td>
                <td><Change value={Number(currency.change)} /></td>
              </tr>
            ))}
          </tbody>
        </table>
      </div>
      <p className="rates-panel__note">Изменение относительно предыдущего действовавшего курса.</p>
    </section>
  );
}