function half(n: number): number {
    return Math.trunc(n / 2);
}

function shout(s: string): string {
    return s + "!";
}

export function run(): void {
    const value: any = 40;
    const word: any = "hey";
    const typed: number = value;
    console.log(typed + 2);
    console.log(half(value));
    console.log(shout(word));
}
