class Stats {
    hits: any = 0;
    label: any = "s";
}

export function run(): void {
    const o: any = new Stats();
    o.hits++;
    o.hits++;
    o.hits += 5;
    o.hits--;
    o.label += o.hits;
    console.log(o.hits);
    console.log(o.label);
    const t = new Stats();
    t.hits = t.hits + 10;
    t.hits *= 3;
    console.log(t.hits + o.hits);
}
