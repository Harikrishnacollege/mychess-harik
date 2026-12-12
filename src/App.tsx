import { useMemo, useRef, useState } from 'react'
import { Chess, type Color, type PieceSymbol, type Square } from 'chess.js'
import { Chessboard } from 'react-chessboard'

type PromotionPiece = 'q' | 'r' | 'b' | 'n'

type PendingPromotion = {
  from: Square
  to: Square
  color: Color
}

const FILES = ['a', 'b', 'c', 'd', 'e', 'f', 'g', 'h']

const pieceNames: Record<PieceSymbol, string> = {
  p: 'pawn',
  n: 'knight',
  b: 'bishop',
  r: 'rook',
  q: 'queen',
  k: 'king',
}

const promotionPieces: Array<{ value: PromotionPiece; label: string; symbol: string }> = [
  { value: 'q', label: 'Queen', symbol: '♛' },
  { value: 'r', label: 'Rook', symbol: '♜' },
  { value: 'b', label: 'Bishop', symbol: '♝' },
  { value: 'n', label: 'Knight', symbol: '♞' },
]

function App() {
  const gameRef = useRef(new Chess())
  const [fen, setFen] = useState(gameRef.current.fen())
  const [selectedSquare, setSelectedSquare] = useState<Square | null>(null)
  const [pendingPromotion, setPendingPromotion] = useState<PendingPromotion | null>(null)
  const [, forceHistoryUpdate] = useState(0)

  const game = gameRef.current
  const history = game.history()
  const verboseHistory = game.history({ verbose: true })
  const lastMove = verboseHistory[verboseHistory.length - 1]
  const isGameOver = game.isGameOver()

  const legalTargets = useMemo(() => {
    if (!selectedSquare || isGameOver) return []
    return game.moves({ square: selectedSquare, verbose: true }).map((move) => move.to)
  }, [fen, isGameOver, selectedSquare, game])

  const boardWidth = 'min(76vw, 620px)'

  const makeMove = (from: Square, to: Square, promotion?: PromotionPiece) => {
    try {
      game.move({ from, to, ...(promotion ? { promotion } : {}) })
      setFen(game.fen())
      forceHistoryUpdate((value) => value + 1)
      setSelectedSquare(null)
      setPendingPromotion(null)
      return true
    } catch {
      return false
    }
  }

  const selectSquare = (square: Square) => {
    if (isGameOver || pendingPromotion) return
    const piece = game.get(square)
    if (!selectedSquare) {
      if (piece?.color === game.turn()) setSelectedSquare(square)
      return
    }

    if (square === selectedSquare) {
      setSelectedSquare(null)
      return
    }

    if (piece?.color === game.turn()) {
      setSelectedSquare(square)
      return
    }

    if (legalTargets.includes(square)) {
      const movingPiece = game.get(selectedSquare)
      const isPromotion = movingPiece?.type === 'p' && (square[1] === '8' || square[1] === '1')
      if (isPromotion) {
        setPendingPromotion({ from: selectedSquare, to: square, color: movingPiece.color })
      } else {
        makeMove(selectedSquare, square)
      }
    }
  }

  const handlePieceDrop = (sourceSquare: Square, targetSquare: Square) => {
    if (isGameOver || pendingPromotion) return false
    const movingPiece = game.get(sourceSquare)
    if (!movingPiece || movingPiece.color !== game.turn()) return false

    const legalMoves = game.moves({ square: sourceSquare, verbose: true })
    if (!legalMoves.some((move) => move.to === targetSquare)) return false

    const isPromotion = movingPiece.type === 'p' && (targetSquare[1] === '8' || targetSquare[1] === '1')
    if (isPromotion) {
      setSelectedSquare(null)
      setPendingPromotion({ from: sourceSquare, to: targetSquare, color: movingPiece.color })
      return false
    }

    return makeMove(sourceSquare, targetSquare)
  }

  const undoMove = () => {
    if (history.length === 0) return
    game.undo()
    setFen(game.fen())
    forceHistoryUpdate((value) => value + 1)
    setSelectedSquare(null)
    setPendingPromotion(null)
  }

  const newGame = () => {
    gameRef.current = new Chess()
    setFen(gameRef.current.fen())
    forceHistoryUpdate((value) => value + 1)
    setSelectedSquare(null)
    setPendingPromotion(null)
  }

  const status = getGameStatus(game)
  const currentTurn = game.turn() === 'w' ? 'White' : 'Black'
  const statusTone = status.kind === 'playing' ? 'neutral' : status.kind === 'check' ? 'warning' : 'success'
  const selectedPiece = selectedSquare ? game.get(selectedSquare) : null
  const boardHelpText = selectedSquare
    ? legalTargets.length > 0
      ? `${selectedPiece ? pieceNames[selectedPiece.type] : 'Piece'} on ${selectedSquare} · possible moves: ${legalTargets.join(', ')}`
      : `${selectedPiece ? pieceNames[selectedPiece.type] : 'Piece'} on ${selectedSquare} has no legal moves`
    : 'Click a piece, then a highlighted square · drag to move'

  const customSquareStyles: Record<string, React.CSSProperties> = {}
  if (selectedSquare) {
    customSquareStyles[selectedSquare] = {
      boxShadow: 'inset 0 0 0 4px rgba(220, 139, 44, 0.88)',
    }
  }
  legalTargets.forEach((square) => {
    const isCapture = Boolean(game.get(square))
    customSquareStyles[square] = {
      background: isCapture
        ? 'radial-gradient(transparent 52%, rgba(221, 121, 40, 0.70) 54%, rgba(221, 121, 40, 0.70) 62%, transparent 64%)'
        : 'radial-gradient(rgba(221, 121, 40, 0.76) 0 15%, transparent 17%)',
    }
  })
  if (lastMove) {
    customSquareStyles[lastMove.from] = {
      ...customSquareStyles[lastMove.from],
      backgroundColor: 'rgba(239, 190, 92, 0.32)',
    }
    customSquareStyles[lastMove.to] = {
      ...customSquareStyles[lastMove.to],
      backgroundColor: 'rgba(239, 190, 92, 0.48)',
    }
  }

  return (
    <div className="app-shell">
      <header className="topbar">
        <div className="topbar-inner">
          <div className="brand-lockup">
            <div className="brand-mark" aria-hidden="true">♟</div>
            <span className="brand-name">PawnLens</span>
            <span className="divider" />
            <span className="breadcrumb">Game 1 · Chess board</span>
          </div>
          <div className={`turn-pill ${statusTone}`}>
            <span className="turn-dot" />
            <span>{status.label}</span>
          </div>
        </div>
      </header>

      <main className="workspace">
        <section className="board-column" aria-label="Chess game">
          <div className="player-strip top-player">
            <div className="player-avatar black-avatar">♟</div>
            <div>
              <p className="player-name">Black</p>
              <p className="player-caption">{game.turn() === 'b' && !isGameOver ? 'Your turn' : 'Waiting'}</p>
            </div>
          </div>

          <div className="board-frame" style={{ width: boardWidth }}>
            <Chessboard
              id="pawnlens-board"
              position={fen}
              boardWidth={620}
              onPieceDrop={handlePieceDrop}
              onSquareClick={selectSquare}
              customSquareStyles={customSquareStyles}
              customDarkSquareStyle={{ backgroundColor: '#718f61' }}
              customLightSquareStyle={{ backgroundColor: '#eee5d0' }}
              customBoardStyle={{ borderRadius: '10px', overflow: 'hidden' }}
              animationDuration={180}
              areArrowsAllowed={false}
              snapToCursor
            />
          </div>

          <div className={`board-help ${selectedSquare ? 'active' : ''}`} role="status">
            {boardHelpText}
          </div>

          <div className="player-strip bottom-player">
            <div className="player-avatar white-avatar">♙</div>
            <div>
              <p className="player-name">White</p>
              <p className="player-caption">{game.turn() === 'w' && !isGameOver ? 'Your turn' : 'Waiting'}</p>
            </div>
            <div className="turn-indicator" aria-label={`${currentTurn} to move`}>
              {currentTurn} to move
            </div>
          </div>
        </section>

        <aside className="side-column">
          <section className="panel status-panel">
            <div className="panel-kicker">GAME STATUS</div>
            <div className="status-heading-row">
              <h1>{status.title}</h1>
              <span className={`status-badge ${statusTone}`}>{status.badge}</span>
            </div>
            <p className="status-copy">{status.description}</p>
            {game.isCheck() && !isGameOver && <div className="check-callout">Check — find a safe move.</div>}
          </section>

          <section className="panel controls-panel">
            <div className="panel-heading-row">
              <h2>Controls</h2>
              <span className="shortcut-hint">Human vs human</span>
            </div>
            <div className="control-grid">
              <button className="button primary-button" onClick={newGame}>
                <span aria-hidden="true">↻</span> New game
              </button>
              <button className="button secondary-button" onClick={undoMove} disabled={history.length === 0}>
                <span aria-hidden="true">↶</span> Undo
              </button>
            </div>
          </section>

          <section className="panel moves-panel">
            <div className="panel-heading-row">
              <h2>Moves</h2>
              <span className="move-count">{history.length} {history.length === 1 ? 'move' : 'moves'}</span>
            </div>
            {history.length === 0 ? (
              <div className="empty-moves">No moves yet. Play a piece to begin.</div>
            ) : (
              <div className="move-list" aria-label="Move history">
                {Array.from({ length: Math.ceil(history.length / 2) }, (_, index) => {
                  const whiteMove = history[index * 2]
                  const blackMove = history[index * 2 + 1]
                  return (
                    <div className="move-row" key={`${whiteMove}-${index}`}>
                      <span className="move-number">{index + 1}.</span>
                      <span className="move-san white-move">{whiteMove}</span>
                      <span className="move-san black-move">{blackMove ?? '—'}</span>
                    </div>
                  )
                })}
              </div>
            )}
          </section>

          <div className="rules-note">
            <span className="rules-icon">♞</span>
            <span>All moves are validated by the chess rules engine, including castling, en passant and promotion.</span>
          </div>
        </aside>
      </main>

      {pendingPromotion && (
        <div className="modal-backdrop" role="presentation">
          <div className="promotion-dialog" role="dialog" aria-modal="true" aria-labelledby="promotion-title">
            <div className="panel-kicker">PAWN PROMOTION</div>
            <h2 id="promotion-title">Choose a piece</h2>
            <p>Promote your pawn on {pendingPromotion.to}.</p>
            <div className="promotion-options">
              {promotionPieces.map((piece) => (
                <button
                  className="promotion-option"
                  key={piece.value}
                  onClick={() => makeMove(pendingPromotion.from, pendingPromotion.to, piece.value)}
                  aria-label={`Promote to ${piece.label}`}
                >
                  <span className={pendingPromotion.color === 'w' ? 'promotion-symbol white-piece' : 'promotion-symbol black-piece'}>
                    {pendingPromotion.color === 'w' ? piece.symbol.replace('♛', '♕').replace('♜', '♖').replace('♝', '♗').replace('♞', '♘') : piece.symbol}
                  </span>
                  <span>{piece.label}</span>
                </button>
              ))}
            </div>
          </div>
        </div>
      )}
    </div>
  )
}

type GameStatus = {
  kind: 'playing' | 'check' | 'complete'
  label: string
  title: string
  badge: string
  description: string
}

function getGameStatus(game: Chess): GameStatus {
  const turn = game.turn() === 'w' ? 'White' : 'Black'
  if (game.isCheckmate()) {
    return {
      kind: 'complete',
      label: 'Game over',
      title: `${turn === 'White' ? 'Black' : 'White'} wins`,
      badge: 'Checkmate',
      description: `${turn} is checkmated. Start a new game to play again.`,
    }
  }
  if (game.isStalemate()) {
    return {
      kind: 'complete',
      label: 'Game over',
      title: 'Draw',
      badge: 'Stalemate',
      description: `${turn} has no legal moves, but is not in check.`,
    }
  }
  if (game.isDraw()) {
    const reason = game.isThreefoldRepetition()
      ? 'Threefold repetition.'
      : game.isInsufficientMaterial()
        ? 'Insufficient material.'
        : 'The fifty-move rule or another draw condition applies.'
    return {
      kind: 'complete',
      label: 'Game over',
      title: 'Draw',
      badge: 'Draw',
      description: reason,
    }
  }
  if (game.isCheck()) {
    return {
      kind: 'check',
      label: `${turn} in check`,
      title: `${turn} to move`,
      badge: 'Check',
      description: 'The king is under attack. Choose a legal response.',
    }
  }
  return {
    kind: 'playing',
    label: `${turn} to move`,
    title: `${turn} to move`,
    badge: 'In play',
    description: 'Select a piece to see its legal moves.',
  }
}

export default App
