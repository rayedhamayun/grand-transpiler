function length(a: number, b: number): number {
    return a * b;
}

function label(n: number): string {
    return "#" + n;
}

export function run(): void {
    const area: any = length(3, 4);
    const tag: any = label(area);
    console.log(area);
    console.log(tag);
}
