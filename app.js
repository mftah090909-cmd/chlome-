(() => {
  const $ = (id) => document.getElementById(id);
  const toastEl = $("toast");
  const state = {
    tabs: [{ title: "علامة تبويب جديدة", url: "" }],
    active: 0,
    history: JSON.parse(localStorage.getItem("ch_history") || "[]"),
    bookmarks: JSON.parse(localStorage.getItem("ch_bookmarks") || "[]"),
    downloads: JSON.parse(localStorage.getItem("ch_downloads") || "[]")
  };
  const engines = {
    google: q => "https://www.google.com/search?q=" + encodeURIComponent(q),
    duck: q => "https://duckduckgo.com/?q=" + encodeURIComponent(q),
    bing: q => "https://www.bing.com/search?q=" + encodeURIComponent(q)
  };
  function toast(msg) {
    toastEl.textContent = msg; toastEl.classList.add("show");
    clearTimeout(toast._t); toast._t = setTimeout(() => toastEl.classList.remove("show"), 2300);
  }
  function normalize(value) {
    const v = value.trim();
    if (!v) return "";
    if (/^(https?:\/\/|file:\/\/)/i.test(v)) return v;
    if (/^[\w.-]+\.[a-z]{2,}([/:?#]|$)/i.test(v)) return "https://" + v;
    return engines[$("engine").value](v);
  }
  function openUrl(value) {
    const url = normalize(value);
    if (!url) return;
    const tab = state.tabs[state.active];
    tab.url = url; tab.title = new URL(url).hostname;
    state.history.unshift({url, at: Date.now()});
    state.history = state.history.slice(0,100);
    localStorage.setItem("ch_history", JSON.stringify(state.history));
    $("address").value = url; renderTabs();
    window.open(url, "_blank", "noopener,noreferrer");
    toast("تم فتح الرابط خارج نموذج المعاينة");
  }
  function renderTabs() {
    $("tabs").querySelectorAll(".tab").forEach((el,i) => {
      el.classList.toggle("active", i === state.active);
      el.textContent = (i === state.active ? "● " : "") + (state.tabs[i].title || "علامة تبويب جديدة");
      el.onclick = () => { state.active = i; $("address").value = state.tabs[i].url; renderTabs(); };
    });
  }
  $("go").onclick = () => openUrl($("address").value);
  $("address").addEventListener("keydown", e => { if (e.key === "Enter") openUrl(e.target.value); });
  $("quickGo").onclick = () => openUrl($("quickSearch").value);
  $("quickSearch").addEventListener("keydown", e => { if (e.key === "Enter") openUrl(e.target.value); });
  $("newTab").onclick = () => { state.tabs.push({title:"علامة تبويب جديدة",url:""}); state.active=state.tabs.length-1; $("address").value=""; renderTabs(); toast("تم إنشاء تبويب جديد"); };
  $("home").onclick = () => { state.tabs[state.active]={title:"علامة تبويب جديدة",url:""}; $("address").value=""; renderTabs(); };
  $("reload").onclick = () => state.tabs[state.active].url ? openUrl(state.tabs[state.active].url) : toast("لا يوجد موقع مفتوح");
  $("back").onclick = () => toast("الرجوع يحتاج محرك تصفح أصلي");
  $("forward").onclick = () => toast("التقدم يحتاج محرك تصفح أصلي");
  $("bookmark").onclick = () => {
    const url = state.tabs[state.active].url || $("address").value.trim();
    if (!url) return toast("افتح موقعاً أولاً");
    if (!state.bookmarks.some(x=>x.url===url)) state.bookmarks.push({url,title:new URL(normalize(url)).hostname});
    localStorage.setItem("ch_bookmarks",JSON.stringify(state.bookmarks)); toast("تم حفظ الموقع في المفضلة");
  };
  $("menu").onclick = () => toast("السجل والمفضلة والتنزيلات من الشريط الجانبي");
  $("langBtn").onclick = () => toast("الواجهة العربية حالياً — دعم الإنجليزية قيد الإضافة");
  document.querySelectorAll(".shortcut").forEach(a => a.addEventListener("click",e=>{e.preventDefault();openUrl(a.href);}));
  document.querySelectorAll(".rail-btn").forEach(b => b.onclick=()=>{
    document.querySelectorAll(".rail-btn").forEach(x=>x.classList.remove("active")); b.classList.add("active");
    const view=b.dataset.view;
    if(view==="home") { $("content").style.display=""; return; }
    $("content").style.display="";
    const labels={bookmarks:"المفضلة",history:"سجل التصفح",downloads:"مركز التنزيلات",settings:"الإعدادات"};
    $("content").innerHTML=`<div class="search-panel"><div class="search-title">${labels[view]}</div><p style="color:#9eacc1;font-size:13px;line-height:2">${view==="bookmarks" ? (state.bookmarks.map(x=>`☆ <a style="color:#5ee7f2" href="${x.url}" target="_blank" rel="noopener">${x.title}</a>`).join("<br>")||"لا توجد مواقع محفوظة بعد") : view==="history" ? (state.history.slice(0,30).map(x=>`◷ <a style="color:#5ee7f2" href="${x.url}" target="_blank" rel="noopener">${x.url}</a>`).join("<br>")||"السجل فارغ") : view==="downloads" ? "التنزيلات الفعلية غير متاحة في نموذج المعاينة. الروابط تفتح خارجياً." : "إعدادات محرك التصفح والتحكم ستضاف عند دمج محرك PS4 الأصلي."}</p></div>`;
  });
  $("clock").textContent = new Date().toLocaleTimeString([], {hour:"2-digit",minute:"2-digit"});
  renderTabs();
})();