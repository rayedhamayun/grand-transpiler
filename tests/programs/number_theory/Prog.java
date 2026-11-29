public class Prog {
    static int gcd(int a, int b) {
        return b == 0 ? a : gcd(b, a % b);
    }

    static int lcm(int a, int b) {
        return a / gcd(a, b) * b;
    }

    static int digitSum(int n) {
        int sum = 0;
        while (n > 0) {
            sum += n % 10;
            n /= 10;
        }
        return sum;
    }

    static boolean isPerfect(int n) {
        int sum = 0;
        for (int d = 1; d < n; d++) {
            if (n % d == 0) {
                sum += d;
            }
        }
        return sum == n;
    }

    static String toBase(int n, int base) {
        if (n < base) {
            return "" + n;
        }
        return toBase(n / base, base) + (n % base);
    }

    public static void run() {
        System.out.println(gcd(84, 36) + " " + gcd(17, 5) + " " + lcm(4, 6) + " " + lcm(21, 6));
        System.out.println(digitSum(98765) + " " + digitSum(0) + " " + digitSum(1001));
        String perfect = "";
        for (int n = 2; n < 500; n++) {
            if (isPerfect(n)) {
                perfect = perfect + n + " ";
            }
        }
        System.out.println(perfect);
        System.out.println(toBase(10, 2) + " " + toBase(255, 8) + " " + toBase(100, 3));
    }
}
