class MathBox {
    static clamp(value: any, low: any, high: any): any {
        if (value < low) {
            return low;
        }
        if (value > high) {
            return high;
        }
        return value;
    }
}

export function run(): void {
    console.log(MathBox.clamp(15, 0, 10));
    console.log(MathBox.clamp(-4, 0, 10));
    console.log(MathBox.clamp(6, 0, 10));
}
