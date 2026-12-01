// icons.cpp - ícones desenhados em código (nuvem com estado)

#include "icons.h"

#include <algorithm>

#include <QApplication>
#include <QPainter>
#include <QPalette>
#include <QPainterPath>
#include <QPixmap>

static QPainterPath CloudPath(qreal s)
{
  QPainterPath p;
  p.addEllipse(QRectF(0.10 * s, 0.38 * s, 0.34 * s, 0.34 * s));
  p.addEllipse(QRectF(0.26 * s, 0.18 * s, 0.46 * s, 0.46 * s));
  p.addEllipse(QRectF(0.56 * s, 0.34 * s, 0.36 * s, 0.36 * s));
  p.addRoundedRect(QRectF(0.10 * s, 0.50 * s, 0.82 * s, 0.24 * s), 0.12 * s, 0.12 * s);
  // união das formas (com a regra par-ímpar padrão, as sobreposições virariam buracos)
  p.setFillRule(Qt::WindingFill);
  return p.simplified();
}

static void DrawArrow(QPainter& g, qreal s, qreal offset, const QColor& color)
{
  QPainterPath a;
  const qreal cx = 0.51 * s, top = 0.30 * s + offset, bottom = 0.66 * s + offset;
  a.moveTo(cx, top);
  a.lineTo(cx + 0.14 * s, top + 0.15 * s);
  a.lineTo(cx + 0.05 * s, top + 0.15 * s);
  a.lineTo(cx + 0.05 * s, bottom);
  a.lineTo(cx - 0.05 * s, bottom);
  a.lineTo(cx - 0.05 * s, top + 0.15 * s);
  a.lineTo(cx - 0.14 * s, top + 0.15 * s);
  a.closeSubpath();
  g.fillPath(a, color);
}

static QPixmap Render(TrayState state, int frame, int size)
{
  QPixmap pm(size, size);
  pm.fill(Qt::transparent);
  QPainter g(&pm);
  g.setRenderHint(QPainter::Antialiasing);
  const qreal s = size;

  QColor cloud("#2f7de1");
  if (state == TrayState::Paused || state == TrayState::Offline) cloud = QColor("#8a8f98");
  g.fillPath(CloudPath(s), cloud);

  const QColor white(Qt::white);
  switch (state)
  {
    case TrayState::Idle:
    {
      // visto: tudo em dia
      QPen pen(white, 0.07 * s, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
      g.setPen(pen);
      g.drawPolyline(QPolygonF({ QPointF(0.37 * s, 0.50 * s), QPointF(0.47 * s, 0.60 * s), QPointF(0.66 * s, 0.40 * s) }));
      break;
    }
    case TrayState::Syncing:
    {
      // seta subindo, em 4 quadros
      const qreal offsets[] = { 0.06, 0.02, -0.02, 0.02 };
      g.setClipPath(CloudPath(s));
      DrawArrow(g, s, offsets[frame % 4] * s, white);
      break;
    }
    case TrayState::Paused:
      g.fillRect(QRectF(0.40 * s, 0.36 * s, 0.07 * s, 0.26 * s), white);
      g.fillRect(QRectF(0.55 * s, 0.36 * s, 0.07 * s, 0.26 * s), white);
      break;
    case TrayState::Offline:
    {
      QPen pen(white, 0.07 * s, Qt::SolidLine, Qt::RoundCap);
      g.setPen(pen);
      g.drawLine(QPointF(0.41 * s, 0.38 * s), QPointF(0.61 * s, 0.58 * s));
      g.drawLine(QPointF(0.61 * s, 0.38 * s), QPointF(0.41 * s, 0.58 * s));
      break;
    }
    case TrayState::Error:
    {
      DrawArrow(g, s, 0.02 * s, white);
      const QRectF badge(0.56 * s, 0.56 * s, 0.42 * s, 0.42 * s);
      g.setPen(Qt::NoPen);
      g.setBrush(QColor("#d93025"));
      g.drawEllipse(badge);
      g.fillRect(QRectF(0.745 * s, 0.63 * s, 0.05 * s, 0.17 * s), white);
      g.fillRect(QRectF(0.745 * s, 0.84 * s, 0.05 * s, 0.05 * s), white);
      break;
    }
  }
  return pm;
}

static QString g_Style = "color";
static QIcon g_Custom;

void SetTrayIconStyle(const QString& style, const QString& file)
{
  g_Style = style;
  g_Custom = style == "custom" && !file.isEmpty() ? QIcon(file) : QIcon();
  if (g_Style == "custom" && g_Custom.isNull()) g_Style = "color"; // imagem inexistente
}

// selo de erro: continua vermelho em qualquer estilo, para não passar despercebido
static void DrawErrorBadge(QPainter& g, qreal s)
{
  const QRectF badge(0.56 * s, 0.56 * s, 0.42 * s, 0.42 * s);
  g.setPen(Qt::NoPen);
  g.setBrush(QColor("#d93025"));
  g.drawEllipse(badge);
  g.fillRect(QRectF(0.745 * s, 0.63 * s, 0.05 * s, 0.17 * s), Qt::white);
  g.fillRect(QRectF(0.745 * s, 0.84 * s, 0.05 * s, 0.05 * s), Qt::white);
}

// monocromático em traço, como os ícones "symbolic" do Plasma
static QPixmap RenderMono(TrayState state, int frame, int size, QColor c)
{
  QPixmap pm(size, size);
  pm.fill(Qt::transparent);
  QPainter g(&pm);
  g.setRenderHint(QPainter::Antialiasing);
  const qreal s = size;
  if (state == TrayState::Offline) c.setAlphaF(0.55);

  const qreal w = std::max(1.2, 0.08 * s);
  QTransform inset; // encolhe um pouco para o traço não ser cortado na borda
  inset.translate(0.5 * s, 0.5 * s).scale(0.9, 0.9).translate(-0.5 * s, -0.5 * s);
  g.setPen(QPen(c, w, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
  g.setBrush(Qt::NoBrush);
  g.drawPath(inset.map(CloudPath(s)));

  QPen mark(c, std::max(1.2, 0.075 * s), Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
  switch (state)
  {
    case TrayState::Idle:
      g.setPen(mark);
      g.drawPolyline(QPolygonF({ QPointF(0.38 * s, 0.53 * s), QPointF(0.47 * s, 0.62 * s), QPointF(0.64 * s, 0.44 * s) }));
      break;
    case TrayState::Syncing:
    {
      const qreal offsets[] = { 0.04, 0.0, -0.04, 0.0 };
      const qreal o = offsets[frame % 4] * s;
      g.setPen(mark);
      g.drawLine(QPointF(0.51 * s, 0.68 * s + o), QPointF(0.51 * s, 0.40 * s + o));
      g.drawPolyline(QPolygonF({ QPointF(0.41 * s, 0.50 * s + o), QPointF(0.51 * s, 0.40 * s + o), QPointF(0.61 * s, 0.50 * s + o) }));
      break;
    }
    case TrayState::Paused:
      g.setPen(Qt::NoPen);
      g.setBrush(c);
      g.drawRect(QRectF(0.41 * s, 0.42 * s, 0.065 * s, 0.22 * s));
      g.drawRect(QRectF(0.545 * s, 0.42 * s, 0.065 * s, 0.22 * s));
      break;
    case TrayState::Offline:
      g.setPen(mark);
      g.drawLine(QPointF(0.43 * s, 0.43 * s), QPointF(0.59 * s, 0.61 * s));
      g.drawLine(QPointF(0.59 * s, 0.43 * s), QPointF(0.43 * s, 0.61 * s));
      break;
    case TrayState::Error:
      DrawErrorBadge(g, s);
      break;
  }
  return pm;
}

// imagem do usuário + selo pequeno do estado no canto
static QPixmap RenderCustom(TrayState state, int frame, int size)
{
  QPixmap pm(size, size);
  pm.fill(Qt::transparent);
  QPainter g(&pm);
  g.setRenderHint(QPainter::Antialiasing);
  const qreal s = size;
  if (state == TrayState::Offline || state == TrayState::Paused) g.setOpacity(0.5);
  g_Custom.paint(&g, QRect(0, 0, size, size));
  g.setOpacity(1.0);

  const QRectF badge(0.56 * s, 0.56 * s, 0.42 * s, 0.42 * s);
  switch (state)
  {
    case TrayState::Error:
      DrawErrorBadge(g, s);
      break;
    case TrayState::Syncing:
    {
      g.setPen(Qt::NoPen);
      g.setBrush(QColor("#2f7de1"));
      g.drawEllipse(badge);
      const qreal o = (frame % 2) * 0.02 * s;
      g.setPen(QPen(Qt::white, std::max(1.0, 0.05 * s), Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
      g.drawLine(QPointF(0.77 * s, 0.90 * s - o), QPointF(0.77 * s, 0.66 * s - o));
      g.drawPolyline(QPolygonF({ QPointF(0.69 * s, 0.74 * s - o), QPointF(0.77 * s, 0.66 * s - o), QPointF(0.85 * s, 0.74 * s - o) }));
      break;
    }
    default:
      break;
  }
  return pm;
}

QIcon MakeTrayIcon(TrayState state, int frame)
{
  QIcon icon;
  for (int size : { 16, 22, 24, 32, 48, 64 })
  {
    if (g_Style == "theme") icon.addPixmap(RenderMono(state, frame, size, qApp->palette().color(QPalette::WindowText)));
    else if (g_Style == "black") icon.addPixmap(RenderMono(state, frame, size, QColor("#232629")));
    else if (g_Style == "white") icon.addPixmap(RenderMono(state, frame, size, QColor("#fcfcfc")));
    else if (g_Style == "custom") icon.addPixmap(RenderCustom(state, frame, size));
    else icon.addPixmap(Render(state, frame, size));
  }
  return icon;
}

QIcon MakeAppIcon()
{
  QIcon icon;
  for (int size : { 32, 48, 64, 128, 256 }) icon.addPixmap(Render(TrayState::Syncing, 2, size));
  return icon;
}
