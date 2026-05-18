/* script.js - canvas-анимация падающих конфетти и праздничного фейерверка */
(function () {
  "use strict";

  var canvas = document.getElementById("confettiCanvas");
  var button = document.getElementById("surpriseButton");
  var context = canvas.getContext("2d");
  var confetti = [];
  var bursts = [];
  var animationFrame = null;
  var lastTime = 0;
  var reducedMotion = window.matchMedia("(prefers-reduced-motion: reduce)").matches;
  var colors = ["#ff4f91", "#ffd36b", "#9f7aea", "#7dd3fc", "#ffffff", "#f0abfc"];

  function randomBetween(min, max) {
    return Math.random() * (max - min) + min;
  }

  function pickColor() {
    return colors[Math.floor(Math.random() * colors.length)];
  }

  function resizeCanvas() {
    var ratio = window.devicePixelRatio || 1;
    var width = window.innerWidth;
    var height = window.innerHeight;

    canvas.width = Math.floor(width * ratio);
    canvas.height = Math.floor(height * ratio);
    canvas.style.width = width + "px";
    canvas.style.height = height + "px";
    context.setTransform(ratio, 0, 0, ratio, 0, 0);
  }

  function makeConfettiPiece(startAbove) {
    var size = randomBetween(5, 12);

    return {
      x: randomBetween(0, window.innerWidth),
      y: startAbove ? randomBetween(-window.innerHeight, -10) : randomBetween(0, window.innerHeight),
      width: size * randomBetween(0.45, 0.85),
      height: size * randomBetween(0.9, 1.55),
      color: pickColor(),
      speed: randomBetween(32, 92),
      drift: randomBetween(-22, 22),
      rotation: randomBetween(0, Math.PI * 2),
      rotationSpeed: randomBetween(-4.2, 4.2),
      wave: randomBetween(0, Math.PI * 2),
      waveSpeed: randomBetween(1.6, 3.4)
    };
  }

  function createConfetti() {
    var amount = Math.min(150, Math.max(70, Math.floor(window.innerWidth / 10)));
    confetti = [];

    for (var i = 0; i < amount; i += 1) {
      confetti.push(makeConfettiPiece(false));
    }
  }

  function drawConfettiPiece(piece) {
    context.save();
    context.translate(piece.x, piece.y);
    context.rotate(piece.rotation);
    context.fillStyle = piece.color;
    context.globalAlpha = 0.92;
    context.shadowColor = "rgba(76, 20, 91, 0.16)";
    context.shadowBlur = 7;
    context.fillRect(-piece.width / 2, -piece.height / 2, piece.width, piece.height);
    context.restore();
  }

  function updateConfettiPiece(piece, delta) {
    piece.wave += piece.waveSpeed * delta;
    piece.x += (piece.drift + Math.sin(piece.wave) * 16) * delta;
    piece.y += piece.speed * delta;
    piece.rotation += piece.rotationSpeed * delta;

    if (piece.y > window.innerHeight + 24) {
      var fresh = makeConfettiPiece(true);
      Object.keys(fresh).forEach(function (key) {
        piece[key] = fresh[key];
      });
    }

    if (piece.x < -24) {
      piece.x = window.innerWidth + 24;
    } else if (piece.x > window.innerWidth + 24) {
      piece.x = -24;
    }
  }

  function makeBurstParticle(x, y) {
    var angle = randomBetween(0, Math.PI * 2);
    var speed = randomBetween(130, 430);
    var size = randomBetween(4, 10);

    return {
      x: x,
      y: y,
      vx: Math.cos(angle) * speed,
      vy: Math.sin(angle) * speed,
      width: size * randomBetween(0.6, 1.1),
      height: size * randomBetween(0.9, 1.7),
      color: pickColor(),
      life: randomBetween(1.3, 2.4),
      age: 0,
      rotation: randomBetween(0, Math.PI * 2),
      rotationSpeed: randomBetween(-8, 8)
    };
  }

  function launchBurst(originX, originY) {
    var particleCount = reducedMotion ? 26 : 90;

    for (var i = 0; i < particleCount; i += 1) {
      bursts.push(makeBurstParticle(originX, originY));
    }
  }

  function launchSurprise() {
    var centerX = window.innerWidth / 2;
    var centerY = Math.min(window.innerHeight * 0.48, 360);

    launchBurst(centerX, centerY);

    if (reducedMotion) {
      draw(0.016);
      return;
    }

    if (!reducedMotion) {
      window.setTimeout(function () {
        launchBurst(window.innerWidth * 0.33, window.innerHeight * 0.38);
      }, 360);

      window.setTimeout(function () {
        launchBurst(window.innerWidth * 0.67, window.innerHeight * 0.42);
      }, 720);

      window.setTimeout(function () {
        launchBurst(centerX, window.innerHeight * 0.32);
      }, 1120);
    }
  }

  function drawBurstParticle(particle) {
    var progress = particle.age / particle.life;
    var alpha = Math.max(0, 1 - progress);

    context.save();
    context.translate(particle.x, particle.y);
    context.rotate(particle.rotation);
    context.globalAlpha = alpha;
    context.fillStyle = particle.color;
    context.shadowColor = particle.color;
    context.shadowBlur = 16 * alpha;
    context.fillRect(-particle.width / 2, -particle.height / 2, particle.width, particle.height);
    context.restore();

    if (progress < 0.28) {
      context.save();
      context.globalAlpha = (0.28 - progress) * 0.9;
      context.strokeStyle = particle.color;
      context.lineWidth = 2;
      context.beginPath();
      context.moveTo(particle.x, particle.y);
      context.lineTo(particle.x - particle.vx * 0.045, particle.y - particle.vy * 0.045);
      context.stroke();
      context.restore();
    }
  }

  function updateBurstParticle(particle, delta) {
    particle.age += delta;
    particle.vy += 180 * delta;
    particle.vx *= 0.992;
    particle.vy *= 0.992;
    particle.x += particle.vx * delta;
    particle.y += particle.vy * delta;
    particle.rotation += particle.rotationSpeed * delta;
  }

  function draw(delta) {
    context.clearRect(0, 0, window.innerWidth, window.innerHeight);

    for (var i = 0; i < confetti.length; i += 1) {
      updateConfettiPiece(confetti[i], delta);
      drawConfettiPiece(confetti[i]);
    }

    for (var j = bursts.length - 1; j >= 0; j -= 1) {
      updateBurstParticle(bursts[j], delta);
      drawBurstParticle(bursts[j]);

      if (bursts[j].age >= bursts[j].life) {
        bursts.splice(j, 1);
      }
    }
  }

  function animate(time) {
    if (!lastTime) {
      lastTime = time;
    }

    var delta = Math.min((time - lastTime) / 1000, 0.033);
    lastTime = time;
    draw(delta);
    animationFrame = window.requestAnimationFrame(animate);
  }

  function start() {
    resizeCanvas();
    createConfetti();

    if (reducedMotion) {
      draw(0.016);
      return;
    }

    animationFrame = window.requestAnimationFrame(animate);
  }

  function handleResize() {
    resizeCanvas();
    createConfetti();
  }

  window.addEventListener("resize", handleResize);
  window.addEventListener("load", start);

  if (button) {
    button.addEventListener("click", launchSurprise);
  }
}());
