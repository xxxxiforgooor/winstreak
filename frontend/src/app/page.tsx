"use client";

import { useState } from "react";
import { ChevronRight, Heart, X } from "lucide-react";

const DISCORD_URL = "https://discord.gg/winstreakers";

const TIERS: readonly { id: string; title: string; price: string; popular?: boolean }[] = [
  { id: "7d", title: "WS Aimbot — 7 DAYS", price: "$20" },
  { id: "30d", title: "WS Aimbot — 30 DAYS", price: "$45", popular: true },
  { id: "lifetime", title: "WS Aimbot — LIFETIME", price: "$90" },
];

const FAQS = [
  {
    q: "Why should I prefer WS?",
    a: "WINSTREAK delivers premium color aimbot technology with humanized mouse movement, months of internal testing, and automated delivery. Our customers get stable performance, responsive support, and a product built for long-term reliability.",
  },
  {
    q: "How do you stay undetected?",
    a: "Our software is engineered with security-first design, continuous updates, and careful behavioral tuning. We monitor detection landscapes and refine our stack so your experience stays as safe and stable as possible.",
  },
  {
    q: "How do I contact support?",
    a: "Open a ticket on our Discord server at discord.gg/winstreakers. Our team responds quickly to purchase questions, setup help, and account support.",
  },
] as const;

const PAYMENTS = ["VISA", "Mastercard", "Binance", "LTC", "USDT"] as const;

const GRID_BG =
  "bg-[linear-gradient(to_right,#80808012_1px,transparent_1px),linear-gradient(to_bottom,#80808012_1px,transparent_1px)] bg-[size:24px_24px]";

const GLASS =
  "bg-white/[0.02] backdrop-blur-xl border border-white/[0.05] rounded-2xl";

const PRODUCT_BODY =
  "The most stable and secure Aimbot on the market is here. All colors are supported with included ";

function Badge() {
  return (
    <span className="inline-flex items-center gap-1 rounded-full border border-emerald-500/40 bg-emerald-500/10 px-3 py-0.5 text-[10px] font-bold uppercase tracking-wider text-emerald-400 shadow-[0_0_12px_rgba(16,185,129,0.15)]">
      <span className="inline-block h-1.5 w-1.5 rounded-full bg-emerald-400 shadow-[0_0_6px_rgba(16,185,129,0.6)]" />
      Undetected
    </span>
  );
}

function MiniToggle({ label, on }: { label: string; on: boolean }) {
  return (
    <div className="flex items-center justify-between py-[3px]">
      <span className="text-[6px] font-semibold uppercase tracking-[0.1em] text-white/35 sm:text-[7px]">{label}</span>
      <div className={`h-[8px] w-[16px] rounded-full ${on ? "bg-gradient-to-r from-red-700 to-red-500 shadow-[0_0_4px_rgba(220,38,38,0.4)]" : "bg-white/[0.06]"}`}>
        <div className={`h-[6px] w-[6px] translate-y-[1px] rounded-full transition-all ${on ? "translate-x-[9px] bg-white" : "translate-x-[1px] bg-white/30"}`} />
      </div>
    </div>
  );
}

function MiniSlider({ label, pct }: { label: string; pct: string }) {
  return (
    <div className="flex items-center justify-between gap-1.5 py-[3px]">
      <span className="text-[6px] font-medium text-white/35 sm:text-[7px]">{label}</span>
      <div className="h-[2px] flex-1 max-w-[60px] rounded-full bg-white/[0.06] sm:max-w-[70px]">
        <div
          className="h-full rounded-full bg-gradient-to-r from-red-700 to-red-500 shadow-[0_0_4px_rgba(220,38,38,0.2)]"
          style={{ width: pct }}
        />
      </div>
    </div>
  );
}

function MiniKeybind({ label, value }: { label: string; value: string }) {
  return (
    <div className="flex items-center justify-between py-[3px]">
      <span className="text-[6px] font-medium text-white/35 sm:text-[7px]">{label}</span>
      <span className="rounded bg-white/[0.04] px-1.5 py-[1px] font-mono text-[5px] text-white/30 sm:text-[6px]">{value}</span>
    </div>
  );
}

function MiniDashboard({ size = "sm" }: { size?: "sm" | "lg" }) {
  const isLg = size === "lg";
  return (
    <div className={`rounded-lg border border-white/[0.06] bg-black/60 backdrop-blur-md ${isLg ? "p-3 sm:p-4" : "p-2.5 sm:p-3"}`}>
      {/* tab bar */}
      <div className={`mb-2 flex rounded-md bg-white/[0.03] p-[2px] ${isLg ? "mb-2.5" : ""}`}>
        {["Aim", "Trigger", "Settings"].map((t, i) => (
          <div
            key={t}
            className={`flex-1 rounded py-[2px] text-center text-[5px] font-bold uppercase tracking-[0.1em] sm:text-[6px] ${
              i === 0
                ? "bg-white/[0.06] text-white/80 shadow-[0_0_6px_rgba(220,38,38,0.08)]"
                : "text-white/20"
            }`}
          >
            {t}
          </div>
        ))}
      </div>

      {/* aim tab content */}
      <MiniToggle label="Aimbot" on={true} />
      <MiniSlider label="Horizontal FOV" pct="72%" />
      <MiniSlider label="Vertical FOV" pct="58%" />
      <MiniSlider label="Aim Speed" pct="45%" />
      <MiniSlider label="Bone Offset" pct="33%" />
      {isLg && (
        <>
          <div className="mt-0.5 grid grid-cols-2 gap-x-1.5">
            <MiniKeybind label="Key 1" value="RMB" />
            <MiniKeybind label="Key 2" value="None" />
          </div>
          <MiniToggle label="Mode: Hold" on={false} />
        </>
      )}
    </div>
  );
}

function HoloCard() {
  return (
    <div className="group relative">
      <div className="absolute -inset-px rounded-2xl bg-gradient-to-b from-red-600/20 via-transparent to-transparent opacity-0 blur-sm transition-opacity duration-700 group-hover:opacity-100" />

      <div className={`${GLASS} relative overflow-hidden shadow-[0_30px_80px_rgba(0,0,0,0.6)]`}>
        <div className="pointer-events-none absolute -right-10 -top-10 h-40 w-40 rounded-full bg-red-600/10 blur-[60px]" />
        <div className="pointer-events-none absolute -bottom-6 -left-6 h-32 w-32 rounded-full bg-red-700/8 blur-[50px]" />

        <div className="relative aspect-[16/10] w-full overflow-hidden">
          <div
            className="absolute inset-0"
            style={{
              background:
                "linear-gradient(145deg, #080808 0%, #150808 30%, #200a0a 55%, #0c0c0c 100%)",
            }}
          />
          <div className="absolute inset-0 bg-[radial-gradient(ellipse_60%_50%_at_65%_45%,rgba(220,38,38,0.35),transparent_70%)]" />
          <div className="absolute inset-0 bg-gradient-to-t from-black/80 to-transparent" />

          <div className="absolute inset-0 flex items-center justify-center px-4 py-3">
            <div className="w-[85%] sm:w-[78%]"><MiniDashboard size="lg" /></div>
          </div>

          <div className="absolute bottom-3 right-3 flex items-center gap-1.5">
            <span className="inline-block h-1 w-1 rounded-full bg-red-500 shadow-[0_0_4px_rgba(220,38,38,0.9)]" />
            <span className="text-[8px] font-semibold uppercase tracking-[0.2em] text-white/25">
              Live Preview
            </span>
          </div>
        </div>

        <div className="relative space-y-3 p-5 sm:p-6">
          <div className="flex items-start justify-between gap-3">
            <div>
              <h3 className="text-sm font-extrabold uppercase tracking-wide text-white sm:text-base">
                WS Aimbot — 30 DAYS
              </h3>
              <p className="mt-0.5 text-[10px] font-medium text-white/40">
                Our Best-Selling Bundle!
              </p>
            </div>
            <Badge />
          </div>

          <div className="flex items-center gap-4">
            <span className="text-xs font-bold uppercase tracking-widest text-red-500">
              Price:
            </span>
            <span className="text-2xl font-black tracking-tight text-white">
              $45
            </span>
          </div>

          <a
            href={DISCORD_URL}
            target="_blank"
            rel="noopener noreferrer"
            className="block w-full rounded-xl border border-white/10 bg-white/[0.03] py-3 text-center text-xs font-bold uppercase tracking-[0.2em] text-white/90 backdrop-blur-sm transition-all duration-500 hover:-translate-y-0.5 hover:border-red-500/40 hover:bg-red-600/10 hover:text-white hover:shadow-[0_0_30px_rgba(220,38,38,0.15)]"
          >
            Purchase
          </a>
        </div>
      </div>
    </div>
  );
}

function TierCard({
  title,
  price,
  popular,
}: {
  title: string;
  price: string;
  popular?: boolean;
}) {
  return (
    <div className="group relative">
      {popular && (
        <div className="absolute -inset-px z-0 rounded-2xl bg-gradient-to-b from-red-600/30 via-red-600/5 to-transparent" />
      )}
      <div
        className={`${GLASS} relative z-10 flex flex-col overflow-hidden shadow-[0_25px_70px_rgba(0,0,0,0.55)] transition-all duration-500 hover:-translate-y-1 hover:border-red-500/30 hover:shadow-[0_0_50px_rgba(220,38,38,0.12)]`}
      >
        {popular && (
          <div className="absolute right-4 top-4 z-20 rounded-full bg-red-600/90 px-3 py-0.5 text-[9px] font-bold uppercase tracking-widest text-white shadow-[0_0_16px_rgba(220,38,38,0.5)]">
            Popular
          </div>
        )}

        <div className="relative aspect-[16/10] w-full overflow-hidden">
          <div
            className="absolute inset-0"
            style={{
              background: popular
                ? "linear-gradient(145deg, #0a0505 0%, #1a0a0a 40%, #2a0d0d 70%, #0a0a0a 100%)"
                : "linear-gradient(145deg, #080808 0%, #0f0808 40%, #180a0a 70%, #0a0a0a 100%)",
            }}
          />
          <div
            className="absolute inset-0"
            style={{
              background: `radial-gradient(ellipse 55% 50% at 60% 50%, rgba(220,38,38,${popular ? "0.3" : "0.15"}), transparent 70%)`,
            }}
          />
          <div className="absolute inset-0 bg-gradient-to-t from-black/70 to-transparent" />

          <div className="absolute inset-0 flex items-center justify-center px-3 py-2">
            <div className="w-[68%] sm:w-[62%]"><MiniDashboard size="sm" /></div>
          </div>

          <div className="absolute bottom-2 right-3 text-[7px] font-medium uppercase tracking-[0.15em] text-white/20">
            {title}
          </div>
        </div>

        <div className="flex flex-1 flex-col p-5 sm:p-6">
          <h3 className="text-sm font-extrabold uppercase tracking-wide text-white sm:text-base">
            {title}
          </h3>
          <p className="mt-2.5 flex-1 text-xs leading-relaxed text-white/45 sm:text-sm">
            {PRODUCT_BODY}
            <span className="font-semibold text-white/70">
              Humanized Mouse Movement!
            </span>
          </p>

          <div className="mt-5 flex items-center justify-between">
            <p className="text-xs font-bold uppercase tracking-widest">
              <span className="text-red-500">Price: </span>
              <span className="text-lg font-black text-white">{price}</span>
            </p>
            <Badge />
          </div>

          <a
            href={DISCORD_URL}
            target="_blank"
            rel="noopener noreferrer"
            className="mt-5 block w-full rounded-xl border border-white/10 bg-white/[0.03] py-3 text-center text-xs font-bold uppercase tracking-[0.2em] text-white/90 backdrop-blur-sm transition-all duration-500 hover:-translate-y-0.5 hover:border-red-500/40 hover:bg-red-600/10 hover:text-white hover:shadow-[0_0_30px_rgba(220,38,38,0.15)]"
          >
            Purchase
          </a>
        </div>
      </div>
    </div>
  );
}

export default function Home() {
  const [banner, setBanner] = useState(true);
  const [faq, setFaq] = useState<number | null>(0);

  return (
    <div className="relative min-h-screen bg-[#050505] text-white selection:bg-red-600/30">
      {/* ── global atmospheric layers ── */}
      <div className="pointer-events-none fixed inset-0 z-0">
        {/* grid */}
        <div className={`absolute inset-0 ${GRID_BG}`} />

        {/* blurred red orbs */}
        <div className="absolute -right-40 -top-40 h-[700px] w-[700px] rounded-full bg-red-700/[0.07] blur-[140px]" />
        <div className="absolute -bottom-60 -left-40 h-[600px] w-[600px] rounded-full bg-red-800/[0.06] blur-[120px]" />
        <div className="absolute left-1/2 top-1/3 h-[400px] w-[400px] -translate-x-1/2 rounded-full bg-red-600/[0.04] blur-[100px]" />

        {/* grain overlay */}
        <div
          className="absolute inset-0 opacity-[0.035]"
          style={{
            backgroundImage:
              "url(\"data:image/svg+xml,%3Csvg viewBox='0 0 256 256' xmlns='http://www.w3.org/2000/svg'%3E%3Cfilter id='n'%3E%3CfeTurbulence type='fractalNoise' baseFrequency='0.9' numOctaves='4' stitchTiles='stitch'/%3E%3C/filter%3E%3Crect width='100%25' height='100%25' filter='url(%23n)'/%3E%3C/svg%3E\")",
            backgroundRepeat: "repeat",
            backgroundSize: "128px 128px",
          }}
        />
      </div>

      {/* ── notification bar ── */}
      {banner && (
        <div className="relative z-20 flex items-center justify-center gap-2.5 border-b border-red-900/30 bg-gradient-to-r from-red-950/60 via-red-900/40 to-red-950/60 px-4 py-2.5 text-center backdrop-blur-md">
          <span className="inline-block h-1.5 w-1.5 animate-pulse rounded-full bg-red-500 shadow-[0_0_8px_rgba(220,38,38,0.8)]" />
          <p className="text-[11px] font-medium tracking-wide text-white/80 sm:text-xs">
            Best price, quality and automated delivery. What are you waiting for?
          </p>
          <button
            type="button"
            onClick={() => setBanner(false)}
            className="absolute right-3 rounded-full p-1 text-white/40 transition-all hover:bg-white/5 hover:text-white"
            aria-label="Dismiss"
          >
            <X className="h-3.5 w-3.5" />
          </button>
        </div>
      )}

      {/* ── navbar ── */}
      <header className="sticky top-0 z-50 border-b border-white/[0.04] bg-[#050505]/60 backdrop-blur-2xl">
        <nav className="relative mx-auto flex max-w-7xl items-center justify-between px-5 py-4 md:px-8">
          <a href="#" className="relative z-10 shrink-0 text-lg font-black tracking-tight md:text-xl">
            <span className="bg-gradient-to-r from-red-500 to-red-700 bg-clip-text text-transparent">
              WIN
            </span>
            <span className="text-white">STREAK</span>
          </a>

          <div className="absolute left-1/2 top-1/2 flex -translate-x-1/2 -translate-y-1/2 items-center rounded-full border border-white/[0.06] bg-white/[0.02] p-1 backdrop-blur-xl">
            <a
              href="#"
              className="rounded-full px-4 py-1.5 text-[10px] font-semibold uppercase tracking-[0.2em] text-white/50 transition-all duration-300 hover:bg-white/[0.04] hover:text-white md:px-5 md:text-[11px]"
            >
              Home
            </a>
            <span className="h-3 w-px bg-white/10" aria-hidden="true" />
            <a
              href="#pricing"
              className="rounded-full px-4 py-1.5 text-[10px] font-semibold uppercase tracking-[0.2em] text-white/50 transition-all duration-300 hover:bg-white/[0.04] hover:text-white md:px-5 md:text-[11px]"
            >
              Product
            </a>
          </div>

          <a
            href={DISCORD_URL}
            target="_blank"
            rel="noopener noreferrer"
            className="relative z-10 shrink-0 rounded-full border border-red-600/50 bg-red-600/[0.06] px-5 py-2 text-[10px] font-bold uppercase tracking-widest text-white/90 backdrop-blur-sm transition-all duration-500 hover:border-red-500/80 hover:bg-red-600/15 hover:shadow-[0_0_30px_rgba(220,38,38,0.25)] md:text-xs"
          >
            Join Discord
          </a>
        </nav>
      </header>

      {/* ── hero ── */}
      <section className="relative z-10 overflow-hidden">
        {/* hero-specific glow */}
        <div className="pointer-events-none absolute right-0 top-0 h-[600px] w-[600px] bg-red-600/[0.06] blur-[150px]" />
        <div className="pointer-events-none absolute -left-40 bottom-0 h-[500px] w-[500px] bg-red-700/[0.04] blur-[120px]" />

        <div className="relative mx-auto grid max-w-7xl gap-10 px-5 py-20 md:grid-cols-2 md:items-center md:gap-16 md:px-8 md:py-32 lg:py-36">
          {/* left: floating holo card */}
          <div className="order-2 md:order-1">
            <HoloCard />
          </div>

          {/* right: copy */}
          <div className="order-1 space-y-8 md:order-2">
            <div className="inline-flex items-center gap-2 rounded-full border border-white/[0.06] bg-white/[0.02] px-4 py-1.5 backdrop-blur-md">
              <span className="h-1 w-1 rounded-full bg-[#5258C3] shadow-[0_0_6px_rgba(82,88,195,0.8)]" />
              <span className="text-[10px] font-medium tracking-wider text-white/60">
                Create a ticket on our{" "}
                <a
                  href={DISCORD_URL}
                  target="_blank"
                  rel="noopener noreferrer"
                  className="text-[#5258C3] transition-colors hover:text-[#5258C3]/80"
                >
                  Discord server
                </a>{" "}
                to buy!
              </span>
            </div>

            <h1 className="text-4xl font-black leading-[1.08] tracking-tight sm:text-5xl lg:text-6xl">
              <span className="bg-gradient-to-b from-white to-neutral-500 bg-clip-text text-transparent">
                Purchase
              </span>
              <br />
              <span className="bg-gradient-to-r from-red-500 via-red-600 to-red-500 bg-clip-text text-transparent drop-shadow-[0_0_30px_rgba(220,38,38,0.4)]">
                VALORANT
              </span>
              <br />
              <span className="bg-gradient-to-b from-white to-neutral-500 bg-clip-text text-transparent">
                Cheats at the
              </span>
              <br />
              <span className="whitespace-nowrap">
                <span className="bg-gradient-to-r from-red-500 via-red-600 to-red-500 bg-clip-text text-transparent drop-shadow-[0_0_30px_rgba(220,38,38,0.4)]">
                  best prices
                </span>
                <span className="bg-gradient-to-b from-white/70 to-neutral-600 bg-clip-text text-transparent">
                  .
                </span>
              </span>
            </h1>

            <p className="max-w-md text-sm leading-relaxed text-white/45 md:text-base">
              Customer satisfaction is very important to us. Our products are
              guaranteed to be of the highest quality. We guarantee you will be
              happy with your purchase.
            </p>

            <a
              href={DISCORD_URL}
              target="_blank"
              rel="noopener noreferrer"
              className="group relative inline-flex items-center gap-2 overflow-hidden rounded-xl bg-gradient-to-b from-red-600 to-red-800 px-8 py-3.5 text-sm font-black uppercase tracking-widest text-white shadow-[inset_0_1px_1px_rgba(255,255,255,0.2),0_0_40px_rgba(220,38,38,0.3)] transition-all duration-500 hover:shadow-[inset_0_1px_1px_rgba(255,255,255,0.3),0_0_60px_rgba(220,38,38,0.5)]"
            >
              <span className="pointer-events-none absolute inset-0 bg-gradient-to-t from-transparent via-white/5 to-white/10 opacity-0 transition-opacity duration-500 group-hover:opacity-100" />
              <span className="relative">Buy Now!</span>
            </a>
          </div>
        </div>
      </section>

      {/* ── payment strip ── */}
      <section className="relative z-10 border-y border-white/[0.04]">
        <div className="mx-auto max-w-5xl px-5 py-6">
          <div className="mb-8 text-center">
            <div className="flex items-center justify-center">
              <span className="h-[1px] w-12 bg-gradient-to-r from-transparent to-red-600/40" />
              <span className="text-[10px] sm:text-xs font-bold tracking-[0.3em] text-neutral-400 uppercase mx-4">
                WINSTREAK.DEV
              </span>
              <span className="h-[1px] w-12 bg-gradient-to-l from-transparent to-red-600/40" />
            </div>
            <h2 className="mt-2 text-3xl md:text-5xl font-black uppercase tracking-tight text-transparent bg-clip-text bg-gradient-to-b from-red-500 to-red-900">
              Payment Methods
            </h2>
          </div>
          <div className="flex flex-wrap items-center justify-center gap-3 md:gap-6">
          {PAYMENTS.map((m) => (
            <div
              key={m}
              className="cursor-pointer select-none rounded-lg border border-white/10 bg-white/[0.02] px-5 py-2.5 text-[10px] font-bold uppercase tracking-[0.25em] text-white/50 backdrop-blur-xl transition-colors duration-300 hover:border-[#dc2626] hover:text-white/80 md:text-xs"
            >
              {m}
            </div>
          ))}
          </div>
        </div>
      </section>

      {/* ── pricing ── */}
      <section id="pricing" className="relative z-10 px-5 py-24 md:px-8 md:py-32">
        {/* section glow */}
        <div className="pointer-events-none absolute left-1/2 top-0 h-[500px] w-[500px] -translate-x-1/2 rounded-full bg-red-700/[0.05] blur-[140px]" />

        <div className="relative mx-auto max-w-7xl">
          <div className="mb-16 text-center">
            <div className="mb-4 flex items-center justify-center gap-5">
              <span className="h-px w-20 bg-gradient-to-r from-transparent to-red-600/40" />
              <span className="text-[10px] font-bold uppercase tracking-[0.4em] text-white/60">
                Winstreak.dev
              </span>
              <span className="h-px w-20 bg-gradient-to-l from-transparent to-red-600/40" />
            </div>
            <h2 className="bg-gradient-to-b from-red-500 to-red-800 bg-clip-text text-4xl font-black uppercase tracking-wide text-transparent md:text-5xl lg:text-6xl">
              Color Aimbot
            </h2>
          </div>

          <div className="grid gap-6 md:grid-cols-3 md:gap-8">
            {TIERS.map((t) => (
              <TierCard
                key={t.id}
                title={t.title}
                price={t.price}
                popular={t.popular}
              />
            ))}
          </div>
        </div>
      </section>

      {/* ── faq ── */}
      <section className="relative z-10 border-t border-white/[0.04] px-5 py-24 md:px-8 md:py-32">
        <div className="mx-auto grid max-w-7xl gap-14 lg:grid-cols-2 lg:gap-20">
          <div>
            <h2 className="text-3xl font-black uppercase leading-tight tracking-wide md:text-4xl lg:text-5xl">
              <span className="bg-gradient-to-b from-white to-neutral-500 bg-clip-text text-transparent">
                Why You Should
              </span>
              <br />
              <span className="bg-gradient-to-b from-white to-neutral-500 bg-clip-text text-transparent">
                Prefer Us?
              </span>
            </h2>
            <p className="mt-8 max-w-lg text-sm leading-relaxed text-white/40 md:text-base">
              We are confident in the quality of the products we sell — customer
              satisfaction is our first priority. All of our products were tested
              for months before sales. All of them received full marks from our
              testers.
            </p>
          </div>

          <div className="space-y-3">
            {FAQS.map((item, i) => {
              const open = faq === i;
              return (
                <div
                  key={item.q}
                  className={`${GLASS} overflow-hidden transition-all duration-500 ${open ? "border-white/[0.08] shadow-[0_0_30px_rgba(220,38,38,0.06)]" : ""}`}
                >
                  <button
                    type="button"
                    onClick={() => setFaq(open ? null : i)}
                    className="flex w-full items-center gap-3 px-5 py-5 text-left transition-colors hover:bg-white/[0.01]"
                  >
                    <ChevronRight
                      className={`h-4 w-4 shrink-0 text-red-500/60 transition-transform duration-300 ${open ? "rotate-90" : ""}`}
                    />
                    <span className="text-sm font-semibold tracking-wide text-white/85">
                      {item.q}
                    </span>
                  </button>
                  <div
                    className={`grid transition-all duration-300 ${open ? "grid-rows-[1fr]" : "grid-rows-[0fr]"}`}
                  >
                    <div className="overflow-hidden">
                      <div className="border-t border-white/[0.04] px-5 py-5 pl-12 text-sm leading-relaxed text-white/40">
                        {item.a}
                      </div>
                    </div>
                  </div>
                </div>
              );
            })}
          </div>
        </div>
      </section>

      {/* ── footer ── */}
      <footer className="relative z-10 border-t border-white/[0.04] px-5 py-16 md:px-8">
        <div className="mx-auto flex max-w-7xl flex-col gap-10 md:flex-row md:items-start md:justify-between">
          <div>
            <p className="text-xl font-black tracking-tight">
              <span className="bg-gradient-to-r from-red-500 to-red-700 bg-clip-text text-transparent">
                WIN
              </span>
              <span className="text-white">STREAK</span>
            </p>
            <p className="mt-4 text-[10px] font-semibold uppercase tracking-[0.2em] text-white/30">
              © 2025–2026 Winstreak.dev — All Rights Reserved
            </p>
            <p className="mt-2 max-w-sm text-[10px] leading-relaxed text-white/25">
              For any issues / complaints please contact us at{" "}
              <a
                href={DISCORD_URL}
                target="_blank"
                rel="noopener noreferrer"
                className="text-white/40 underline decoration-white/10 underline-offset-2 transition-colors hover:text-red-500"
              >
                discord.gg/winstreakers
              </a>
            </p>
          </div>

          <div className="flex flex-col items-start gap-5 md:items-end">
            <a
              href={DISCORD_URL}
              target="_blank"
              rel="noopener noreferrer"
              className={`${GLASS} rounded-full px-7 py-2.5 text-xs font-bold uppercase tracking-widest text-white/80 transition-all duration-500 hover:border-red-500/40 hover:text-white hover:shadow-[0_0_25px_rgba(220,38,38,0.12)]`}
            >
              Support
            </a>
            <a
              href={DISCORD_URL}
              target="_blank"
              rel="noopener noreferrer"
              className="flex items-center gap-2 text-sm font-semibold text-white/50 transition-colors duration-300 hover:text-red-500"
            >
              .gg/winstreakers
              <Heart className="h-4 w-4 fill-red-600 text-red-600" />
            </a>
          </div>
        </div>
      </footer>
    </div>
  );
}
