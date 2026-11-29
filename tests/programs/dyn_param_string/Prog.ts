function wrap(text: any, edge: any): any {
    return edge + text + edge;
}

export function run(): void {
    console.log(wrap("core", "*"));
    console.log(wrap(wrap("x", "-"), "|"));
}
