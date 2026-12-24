import { ExternalLink, Landmark, RefreshCw } from 'lucide-react';

export default function Header({ date, loading, onRefresh }) {
  return (
    <header className="topbar">
      <div className="topbar__inner">
        <a className="brand" href="#top" aria-label="Курсы валют — на главную">
          <span className="brand__mark">
            <Landmark size={20} strokeWidth={2} />
          </span>
          <span className="brand__name">
            <strong>Курсы валют</strong>
            <span>Банк России</span>
          </span>
        </a>

        <div className="topbar__actions">
          <a
            className="source-link"
            href="https://www.cbr.ru/currency_base/daily/"
            target="_blank"
            rel="noreferrer"
          >
            <span>Источник данных</span>
            <ExternalLink size={14} />
          </a>
          <button
            className="icon-button"
            type="button"
            onClick={onRefresh}
            disabled={loading}
            aria-label="Обновить курсы"
            title="Обновить курсы"
          >
            <RefreshCw className={loading ? 'is-spinning' : ''} size={17} />
          </button>
        </div>
      </div>
      <div className="topbar__date">
        <span className="status-dot" />
        {date ? 'Курсы действуют с ' + date : 'Официальные курсы валют'}
      </div>
    </header>
  );
}