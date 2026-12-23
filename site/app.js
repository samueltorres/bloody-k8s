(() => {
  const root = document.documentElement;

  // Dark / light theme toggle
  const savedTheme = localStorage.getItem("bk8s-site-theme");
  const prefersLight = window.matchMedia && window.matchMedia("(prefers-color-scheme: light)").matches;
  root.setAttribute("data-theme", savedTheme || (prefersLight ? "light" : "dark"));

  document.getElementById("theme-toggle").addEventListener("click", () => {
    const next = root.getAttribute("data-theme") === "dark" ? "light" : "dark";
    root.setAttribute("data-theme", next);
    localStorage.setItem("bk8s-site-theme", next);
  });

  // Install tabs & copy button
  const installTabs = Array.from(document.querySelectorAll(".install-tab"));
  const installCode = document.getElementById("install-code");
  const copyBtn = document.getElementById("copy-btn");

  installTabs.forEach((tab) => {
    tab.addEventListener("click", () => {
      installTabs.forEach((t) => {
        t.classList.remove("active");
        t.setAttribute("aria-selected", "false");
      });
      tab.classList.add("active");
      tab.setAttribute("aria-selected", "true");
      installCode.textContent = tab.dataset.cmd;
      copyBtn.textContent = "Copy";
    });
  });

  copyBtn.addEventListener("click", async () => {
    const text = installCode.textContent;
    try {
      await navigator.clipboard.writeText(text);
      copyBtn.textContent = "Copied";
      setTimeout(() => (copyBtn.textContent = "Copy"), 1600);
    } catch {
      copyBtn.textContent = "Failed";
      setTimeout(() => (copyBtn.textContent = "Copy"), 1600);
    }
  });

  // Interactive demo tour
  const scenes = {
    overview: {
      src: "../docs/demos/overview.gif",
      title: "bloody-k8s --demo",
      alt: "bloody-k8s overview demo",
      caption:
        "Browse pods across namespaces, filter live, jump anywhere with the fuzzy command palette, and switch themes on the fly."
    },
    triage: {
      src: "../docs/demos/triage-diagnostics.gif",
      title: "bloody-k8s --demo  [triage: ! / diagnose: X]",
      alt: "Cluster-wide triage and incident diagnostics demo",
      caption:
        "Rank unhealthy workloads across namespaces with !, jump into deterministic root-cause diagnostics with X, and step back with Backspace."
    },
    relations: {
      src: "../docs/demos/relations-logs.gif",
      title: "bloody-k8s --demo  [relations: R / logs: l]",
      alt: "Multi-hop relations and workload logs demo",
      caption:
        "Trace live dependency graphs from Ingress to Service to Pods to Node, and stream JSON pretty-printed logs across matching pods."
    },
    secrets: {
      src: "../docs/demos/secrets-diff.gif",
      title: "bloody-k8s --demo  [decode: x / snapshot diff: B, D]",
      alt: "Safe secret decode and snapshot diff demo",
      caption:
        "Secrets stay masked by default and decode strictly in memory. Bookmark any table before a change and diff cell-by-cell afterward."
    }
  };

  // Preload demo GIFs so switching feels instant
  Object.values(scenes).forEach((s) => {
    const img = new Image();
    img.src = s.src;
  });

  const tourTabs = Array.from(document.querySelectorAll(".tour-tab"));
  const tourImg = document.getElementById("tour-img");
  const tourTitle = document.getElementById("tour-title");
  const tourCaption = document.getElementById("tour-caption");

  function selectScene(key) {
    const scene = scenes[key];
    if (!scene) return;
    tourTabs.forEach((t) => {
      const active = t.dataset.scene === key;
      t.classList.toggle("active", active);
      t.setAttribute("aria-selected", String(active));
    });
    tourImg.src = scene.src;
    tourImg.alt = scene.alt;
    tourTitle.textContent = scene.title;
    tourCaption.textContent = scene.caption;
  }

  tourTabs.forEach((tab) => {
    tab.addEventListener("click", () => selectScene(tab.dataset.scene));
  });

  // Allow arrow keys to cycle demos when focused inside #tour or not typing
  const sceneKeys = Object.keys(scenes);
  window.addEventListener("keydown", (e) => {
    if (e.target.matches("input, textarea") || e.metaKey || e.ctrlKey || e.altKey) return;
    if (e.key !== "ArrowRight" && e.key !== "ArrowLeft") return;
    const activeIdx = tourTabs.findIndex((t) => t.classList.contains("active"));
    if (activeIdx === -1) return;
    const nextIdx =
      e.key === "ArrowRight"
        ? (activeIdx + 1) % sceneKeys.length
        : (activeIdx - 1 + sceneKeys.length) % sceneKeys.length;
    selectScene(sceneKeys[nextIdx]);
  });

  // Theme family accent swatch preview
  const swatches = Array.from(document.querySelectorAll(".swatch"));
  swatches.forEach((btn) => {
    btn.addEventListener("click", () => {
      swatches.forEach((s) => s.classList.remove("active"));
      btn.classList.add("active");
      root.setAttribute("data-accent", btn.dataset.accent);
    });
  });
})();
