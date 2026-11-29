let best: any = null;

function offer(score: number): void {
    if (best === null || score > best) {
        best = score;
    }
}

export function run(): void {
    console.log(best === null ? "no best yet" : "has best");
    offer(4);
    offer(11);
    offer(7);
    console.log("best " + best);
    console.log(best * 2);
}
