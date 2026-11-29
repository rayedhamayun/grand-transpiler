function kind(value: any): string {
    if (typeof value === "number") {
        return "number " + (value + 1);
    }
    if (typeof value === "string") {
        return "string " + value;
    }
    return "something else";
}

export function run(): void {
    console.log(kind(41));
    console.log(kind("abc"));
    console.log(kind(true));
}
