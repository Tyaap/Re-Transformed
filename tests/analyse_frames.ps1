# Not from the original game: looks at a burst of captured frames (SART_CAPTURE, run_game_tests.ps1 -Capture) for
# glitches. A burst folder holds frame_NNN.bmp and frames.csv (per frame: when its time was sampled, the clock's 60 Hz
# steps so far and how far towards the next (alpha), whether it rendered without an update). Written into the folder:
#   sheet_N.png   the frames, 16 a sheet, labelled with the time since the last, the tick and alpha (R: render-only)
#   diff_N.png    what changed since the frame before (amplified), the same layout
#   stutter.png   areas that change on tick frames only (red) or on render-only frames only (blue), over a frame:
#                 an object drawn at its last tick and not blended moves only when a tick runs (each area's largest
#                 tick frame left out: a one-off step at a tick is a state switch)
#   flicker.png   areas brighter on render-only frames than on tick frames (yellow) or the reverse (magenta), once
#                 smooth motion is taken out: an effect drawn on one kind of frame only
#   analysis.txt  the numbers per frame and the summary below
# Checks: the shown time (tick + alpha) never goes back; no frame repeats the one before while the time moves on;
# image change per shown millisecond without sudden jumps; how much of the screen stutters; no tick's frames show
# something the ticks either side of it do not (odd: a state drawn for one tick and gone again).
param(
    [Parameter(Mandatory = $true)][string]$Folder
)
$ErrorActionPreference = "Stop"

if (-not ("SartFrames" -as [type])) {
Add-Type -ReferencedAssemblies System.Drawing -TypeDefinition @"
using System;
using System.Collections.Generic;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.Drawing.Imaging;
using System.Globalization;
using System.IO;
using System.Runtime.InteropServices;
using System.Text;

public static class SartFrames
{
    public class Result
    {
        public int Frames, RenderOnly, Backwards, Frozen, Jumps, Odd, StutterBlocks, Blocks, FlickerBlocks;
        public double FlickerArea, FlickerLimit;
        public double StutterArea, MaxLagMs, MeanFrameMs, PresentSpreadMs;
        public string Summary;
    }

    const int Block = 20;

    static byte[] Gray(Bitmap bmp)
    {
        int w = bmp.Width, h = bmp.Height;
        BitmapData data = bmp.LockBits(new Rectangle(0, 0, w, h), ImageLockMode.ReadOnly, PixelFormat.Format24bppRgb);
        byte[] raw = new byte[data.Stride * h];
        Marshal.Copy(data.Scan0, raw, 0, raw.Length);
        bmp.UnlockBits(data);
        byte[] g = new byte[w * h];
        for (int y = 0; y < h; y++)
            for (int x = 0; x < w; x++)
            {
                int o = y * data.Stride + x * 3;
                g[y * w + x] = (byte)((raw[o] * 29 + raw[o + 1] * 150 + raw[o + 2] * 77) >> 8);
            }
        return g;
    }

    static double MeanDiff(byte[] a, byte[] b)
    {
        long sum = 0;
        for (int i = 0; i < a.Length; i++) sum += Math.Abs(a[i] - b[i]);
        return (double)sum / a.Length;
    }

    static Bitmap DiffImage(byte[] a, byte[] b, int w, int h)
    {
        Bitmap bmp = new Bitmap(w, h, PixelFormat.Format24bppRgb);
        BitmapData data = bmp.LockBits(new Rectangle(0, 0, w, h), ImageLockMode.WriteOnly, PixelFormat.Format24bppRgb);
        byte[] raw = new byte[data.Stride * h];
        for (int y = 0; y < h; y++)
            for (int x = 0; x < w; x++)
            {
                int d = Math.Abs(a[y * w + x] - b[y * w + x]) * 4;
                byte v = (byte)Math.Min(255, d);
                int o = y * data.Stride + x * 3;
                raw[o] = v; raw[o + 1] = v; raw[o + 2] = v;
            }
        Marshal.Copy(raw, 0, data.Scan0, raw.Length);
        bmp.UnlockBits(data);
        return bmp;
    }

    static void Sheet(List<Bitmap> images, List<string> labels, int first, string path)
    {
        const int cols = 4, tw = 320, th = 180, bar = 16;
        int count = Math.Min(16, images.Count - first);
        int rows = (count + cols - 1) / cols;
        using (Bitmap sheet = new Bitmap(cols * tw, rows * (th + bar)))
        using (Graphics g = Graphics.FromImage(sheet))
        using (Font font = new Font("Consolas", 9f))
        {
            g.Clear(Color.Black);
            g.InterpolationMode = InterpolationMode.HighQualityBilinear;
            for (int k = 0; k < count; k++)
            {
                int x = (k % cols) * tw, y = (k / cols) * (th + bar);
                if (images[first + k] != null) g.DrawImage(images[first + k], x, y + bar, tw, th);
                g.DrawString(labels[first + k], font, Brushes.White, x + 2, y + 1);
            }
            sheet.Save(path, ImageFormat.Png);
        }
    }

    public static Result Analyse(string folder)
    {
        CultureInfo inv = CultureInfo.InvariantCulture;
        string[] lines = File.ReadAllLines(Path.Combine(folder, "frames.csv"));
        List<double> time = new List<double>(), tick = new List<double>(), present = new List<double>();
        List<int> ro = new List<int>();
        List<double> alpha = new List<double>();
        for (int i = 1; i < lines.Length; i++)
        {
            string[] f = lines[i].Split(',');
            if (f.Length < 6) continue;
            time.Add(double.Parse(f[1], inv));
            present.Add(double.Parse(f[2], inv));
            tick.Add(double.Parse(f[3], inv));
            alpha.Add(double.Parse(f[4], inv));
            ro.Add(int.Parse(f[5], inv));
        }
        int n = time.Count;
        Result r = new Result();
        r.Frames = n;
        if (n < 2) { r.Summary = "too few frames"; return r; }

        List<byte[]> gray = new List<byte[]>();
        int w = 0, h = 0;
        List<Bitmap> thumbs = new List<Bitmap>();
        for (int i = 0; i < n; i++)
        {
            using (Bitmap bmp = new Bitmap(Path.Combine(folder, string.Format("frame_{0:D3}.bmp", i))))
            {
                w = bmp.Width; h = bmp.Height;
                gray.Add(Gray(bmp));
                thumbs.Add(new Bitmap(bmp, 320, 180));
            }
        }

        // shown time in ms: the steps plus alpha, at 60 a second (the loop draws one step behind that)
        double[] shown = new double[n];
        for (int i = 0; i < n; i++) shown[i] = (tick[i] + alpha[i]) * 1000.0 / 60.0;

        int bw = w / Block, bh = h / Block;
        r.Blocks = bw * bh;
        double[] eTick = new double[bw * bh], eRo = new double[bw * bh], eTickMax = new double[bw * bh];
        double tTick = 0, tRo = 0;
        double[] mad = new double[n], dShown = new double[n], dWall = new double[n];
        double[][] blocks = new double[n][];
        for (int i = 1; i < n; i++)
        {
            dWall[i] = time[i] - time[i - 1];
            dShown[i] = shown[i] - shown[i - 1];
            byte[] a = gray[i - 1], b = gray[i];
            double sum = 0;
            double[] block = new double[bw * bh];
            for (int y = 0; y < bh * Block; y++)
                for (int x = 0; x < bw * Block; x++)
                {
                    int d = Math.Abs(a[y * w + x] - b[y * w + x]);
                    sum += d;
                    block[(y / Block) * bw + x / Block] += d;
                }
            mad[i] = sum / (bw * bh * Block * Block);
            blocks[i] = block;
        }

        // the shown time should keep up with the wall clock: its lag behind it, relative to the first frame
        double lagMax = 0;
        for (int i = 1; i < n; i++)
        {
            double lag = (time[i] - time[0]) - (shown[i] - shown[0]);
            lagMax = Math.Max(lagMax, Math.Abs(lag));
        }
        r.MaxLagMs = lagMax;
        // pacing: when each frame reaches the screen (its present) less the time it shows; any spread is motion
        // landing unevenly on the display (a frame that took longer to build shows a staler time)
        double pMin = double.MaxValue, pMax = double.MinValue;
        for (int i = 0; i < n; i++)
        {
            double gap = present[i] - (shown[i] - shown[0]);
            pMin = Math.Min(pMin, gap); pMax = Math.Max(pMax, gap);
        }
        r.PresentSpreadMs = pMax - pMin;
        r.MeanFrameMs = (time[n - 1] - time[0]) / (n - 1);

        // change per shown ms, against the median of its neighbours: a jump is over 2.5 times it, or a frame that
        // repeats while the shown time moved on (frozen)
        double[] rate = new double[n];
        for (int i = 1; i < n; i++) rate[i] = dShown[i] > 0.05 ? mad[i] / dShown[i] : -1;
        string[] flag = new string[n];
        for (int i = 1; i < n; i++)
        {
            flag[i] = "";
            if (ro[i] != 0) r.RenderOnly++;
            if (dShown[i] < -0.05) { r.Backwards++; flag[i] += " BACK"; }
            if (dShown[i] > 0.5 && mad[i] < 0.02)
            {
                // a repeat counts when the motion around it would have changed this frame by over a level: a still
                // menu repeats its frames, and a slow drift moves under a level a frame at high frame rates
                List<double> moving = new List<double>();
                for (int j = Math.Max(1, i - 4); j <= Math.Min(n - 1, i + 4); j++) if (j != i && rate[j] >= 0) moving.Add(rate[j]);
                moving.Sort();
                if (moving.Count > 0 && moving[moving.Count / 2] * dShown[i] > 1.0) { r.Frozen++; flag[i] += " FROZEN"; }
            }
            if (rate[i] < 0) continue;
            List<double> near = new List<double>();
            for (int j = Math.Max(1, i - 4); j <= Math.Min(n - 1, i + 4); j++) if (j != i && rate[j] >= 0) near.Add(rate[j]);
            if (near.Count < 3) continue;
            near.Sort();
            double median = near[near.Count / 2];
            if (median > 0.01 && rate[i] > 2.5 * median && mad[i] > 0.5) { r.Jumps++; flag[i] += " JUMP"; }
        }

        // odd frames: the frames are grouped by tick; a frame far from both the last frame of the tick before and the
        // first of the tick after (over 3 levels, and 1.2 times those two apart) shows a state neither has. The
        // frame-time shift drawing one tick wrong does this (a key frame's colour wrapping hid the cloud
        // transition's sky for a tick) while the flicker test, by frame type, sees nothing.
        {
            List<int> starts = new List<int>();
            for (int i = 0; i < n; i++) if (i == 0 || tick[i] != tick[i - 1]) starts.Add(i);
            for (int k = 1; k + 1 < starts.Count; k++)
            {
                int before = starts[k] - 1, after = starts[k + 1];
                double apart = MeanDiff(gray[before], gray[after]);
                for (int i = starts[k]; i < after; i++)
                {
                    double near = Math.Min(MeanDiff(gray[i], gray[before]), MeanDiff(gray[i], gray[after]));
                    if (near > 3.0 && near > 1.2 * apart) { r.Odd++; if (i > 0) flag[i] += " ODD"; }
                }
            }
        }

        // change on tick frames and on render-only frames, per block. Each frame counts against the whole screen's
        // change per shown ms around it (over the frames within 4 of it, both kinds), so a stretch where everything
        // moves slower (after a respot) or faster does not read as stutter when the two kinds of frame fall
        // unevenly in it; a jump (a cut: the whole screen changes once) is left out.
        for (int i = 1; i < n; i++)
        {
            if (dShown[i] <= 0 || flag[i].Contains("JUMP")) continue;
            double nearChange = 0, nearMs = 0;
            for (int j = Math.Max(1, i - 4); j <= Math.Min(n - 1, i + 4); j++)
            {
                if (dShown[j] <= 0 || flag[j].Contains("JUMP")) continue;
                nearChange += mad[j];
                nearMs += dShown[j];
            }
            double local = nearMs > 0 ? nearChange / nearMs : 0;
            if (local < 0.001) continue;
            double[] e = ro[i] != 0 ? eRo : eTick;
            for (int k = 0; k < blocks[i].Length; k++)
            {
                double c = blocks[i][k] / (Block * Block) / local;
                e[k] += c;
                if (ro[i] == 0 && c > eTickMax[k]) eTickMax[k] = c;
            }
            if (ro[i] != 0) tRo += dShown[i]; else tTick += dShown[i];
        }

        // the stutter map: change per shown ms on tick frames against render-only frames, per block. A block's largest
        // tick frame is left out: a state switched at one tick (a button pressed, a highlight gone) is a step, and
        // stutter is motion that keeps to the ticks
        double[] q = new double[bw * bh];
        bool haveBoth = tTick > 0 && tRo > 0;
        if (haveBoth)
        {
            for (int k = 0; k < q.Length; k++)
            {
                double onTicks = eTick[k] - eTickMax[k];
                double rt = onTicks / tTick, rr = eRo[k] / tRo;
                double level = (onTicks + eRo[k]) / (tTick + tRo);  // mean change per ms
                q[k] = level < 0.05 ? 1.0 : (rt + 0.01) / (rr + 0.01);
                if (q[k] > 3.0) r.StutterBlocks++;
            }
            r.StutterArea = (double)r.StutterBlocks / q.Length;
            int mid = n / 2;
            using (Bitmap frame = new Bitmap(Path.Combine(folder, string.Format("frame_{0:D3}.bmp", mid))))
            using (Bitmap map = new Bitmap(w * 2, h * 2))
            using (Graphics g = Graphics.FromImage(map))
            using (Font font = new Font("Consolas", 11f))
            {
                g.DrawImage(frame, 0, 0, w * 2, h * 2);
                using (Brush dim = new SolidBrush(Color.FromArgb(110, 0, 0, 0))) g.FillRectangle(dim, 0, 0, w * 2, h * 2);
                for (int by = 0; by < bh; by++)
                    for (int bx = 0; bx < bw; bx++)
                    {
                        double v = q[by * bw + bx];
                        Color c;
                        if (v > 1.5) c = Color.FromArgb((int)Math.Min(200, (v - 1.5) * 60), 255, 0, 0);
                        else if (v < 0.67) c = Color.FromArgb((int)Math.Min(200, (1.0 / v - 1.5) * 60), 0, 80, 255);
                        else continue;
                        using (Brush b = new SolidBrush(c)) g.FillRectangle(b, bx * Block * 2, by * Block * 2, Block * 2, Block * 2);
                    }
                g.DrawString(string.Format("red: changes on tick frames only   blue: on render-only frames only   ({0:P1} of the screen over 3x)", r.StutterArea),
                    font, Brushes.White, 4, 4);
                map.Save(Path.Combine(folder, "stutter.png"), ImageFormat.Png);
            }
        }

        // flicker tied to the frame type: per 10-pixel block, each frame's brightness less the time-weighted mean of
        // its two neighbours (what is left once smooth motion is taken out), averaged over render-only frames and over tick
        // frames. Something drawn on one kind of frame only leaves the two averages apart; texture shimmer and
        // motion do not depend on the frame type and average out. A block flickers when they differ by over 2 levels.
        const int FB = 10;
        int fw = w / FB, fh = h / FB;
        double[] sumR = new double[fw * fh], sumT = new double[fw * fh], sqR = new double[fw * fh], sqT = new double[fw * fh];
        int countR = 0, countT = 0;
        for (int i = 1; i < n - 1; i++)
        {
            double[] v0 = new double[fw * fh], v1 = new double[fw * fh], v2 = new double[fw * fh];
            byte[] p0 = gray[i - 1], p1 = gray[i], p2 = gray[i + 1];
            for (int y = 0; y < fh * FB; y++)
                for (int x = 0; x < fw * FB; x++)
                {
                    int o = y * w + x, k = (y / FB) * fw + x / FB;
                    v0[k] += p0[o]; v1[k] += p1[o]; v2[k] += p2[o];
                }
            double[] sum = ro[i] != 0 ? sumR : sumT, sq = ro[i] != 0 ? sqR : sqT;
            // the neighbours weighted by the time shown, so smooth motion at uneven frame lengths (tick frames are the
            // long ones) leaves no residual tied to the frame type
            double span = shown[i + 1] - shown[i - 1];
            double wt = span > 1e-6 ? (shown[i] - shown[i - 1]) / span : 0.5;
            for (int k = 0; k < v1.Length; k++)
            {
                double d = (v1[k] - ((1.0 - wt) * v0[k] + wt * v2[k])) / (FB * FB);
                sum[k] += d;
                sq[k] += d * d;
            }
            if (ro[i] != 0) countR++; else countT++;
        }
        double[] phase = new double[fw * fh];
        // frames alternating render-only and tick throughout (a 120 Hz display of 60 Hz ticks): the frame type is the
        // frame's parity, and fine texture strobing at two frames' period (road markings at speed) splits the same
        // way, so only a larger difference counts there. Other cadences (two render-only frames to a tick at 144 Hz)
        // keep the two apart, and an effect drawn differently on one frame type shows several levels anyway.
        int changes = 0;
        for (int i = 1; i < n; i++) if ((ro[i] != 0) != (ro[i - 1] != 0)) changes++;
        double limit = n > 2 && changes >= (n - 1) * 0.9 ? 4.0 : 2.0;
        r.FlickerLimit = limit;
        if (countR > 2 && countT > 2)
        {
            for (int k = 0; k < phase.Length; k++)
            {
                // the residual alternates sign with the frame type; render-only minus tick, halved back to levels
                double mR = sumR[k] / countR, mT = sumT[k] / countT;
                double vR = Math.Max(0.0, sqR[k] / countR - mR * mR), vT = Math.Max(0.0, sqT[k] / countT - mT * mT);
                double se = Math.Sqrt(vR / countR + vT / countT);
                // only a difference over 4 standard errors counts: fast moving texture is noisy whatever the frame type
                phase[k] = Math.Abs(mR - mT) > 4.0 * se ? 0.5 * (mR - mT) : 0.0;
            }
            // a block counts when a neighbour flickers the same way: an effect drawn differently on one frame type
            // covers several blocks with one sign, while noise leaves single blocks and the strobing of fast, fine
            // texture near the camera (cobbles at speed) leaves both signs side by side
            for (int by = 0; by < fh; by++)
                for (int bx = 0; bx < fw; bx++)
                {
                    if (Math.Abs(phase[by * fw + bx]) <= limit) continue;
                    bool neighbour = false;
                    for (int dy = -1; dy <= 1 && !neighbour; dy++)
                        for (int dx = -1; dx <= 1 && !neighbour; dx++)
                        {
                            int nx = bx + dx, ny = by + dy;
                            if ((dx != 0 || dy != 0) && nx >= 0 && ny >= 0 && nx < fw && ny < fh && Math.Abs(phase[ny * fw + nx]) > limit
                                && Math.Sign(phase[ny * fw + nx]) == Math.Sign(phase[by * fw + bx]))
                                neighbour = true;
                        }
                    if (neighbour) r.FlickerBlocks++;
                }
        }
        r.FlickerArea = (double)r.FlickerBlocks / phase.Length;
        {
            int mid = n / 2;
            using (Bitmap frame = new Bitmap(Path.Combine(folder, string.Format("frame_{0:D3}.bmp", mid))))
            using (Bitmap map = new Bitmap(w * 2, h * 2))
            using (Graphics g = Graphics.FromImage(map))
            using (Font font = new Font("Consolas", 11f))
            {
                g.DrawImage(frame, 0, 0, w * 2, h * 2);
                using (Brush dim = new SolidBrush(Color.FromArgb(110, 0, 0, 0))) g.FillRectangle(dim, 0, 0, w * 2, h * 2);
                for (int by = 0; by < fh; by++)
                    for (int bx = 0; bx < fw; bx++)
                    {
                        double v = phase[by * fw + bx];
                        if (Math.Abs(v) <= 1.0) continue;
                        int a = (int)Math.Min(230, 40 + Math.Abs(v) * 25);
                        Color c = v > 0 ? Color.FromArgb(a, 255, 230, 0) : Color.FromArgb(a, 255, 0, 255);
                        using (Brush br = new SolidBrush(c)) g.FillRectangle(br, bx * FB * 2, by * FB * 2, FB * 2, FB * 2);
                    }
                g.DrawString(string.Format("flicker with the frame type: yellow brighter on render-only frames, magenta on tick frames ({0:P1} of the screen)", r.FlickerArea),
                    font, Brushes.White, 4, 4);
                map.Save(Path.Combine(folder, "flicker.png"), ImageFormat.Png);
            }
        }

        List<string> labels = new List<string>();
        List<Bitmap> diffs = new List<Bitmap>();
        for (int i = 0; i < n; i++)
        {
            labels.Add(string.Format(inv, "#{0} {1:+0.0;-0.0}ms s{2} a{3:F2}{4}{5}", i, i > 0 ? dWall[i] : 0.0, tick[i], alpha[i], ro[i] != 0 ? " R" : "", i > 0 ? flag[i] : ""));
            if (i == 0) { diffs.Add(null); continue; }
            using (Bitmap d = DiffImage(gray[i - 1], gray[i], w, h)) diffs.Add(new Bitmap(d, 320, 180));
        }
        for (int s = 0; s * 16 < n; s++)
        {
            Sheet(thumbs, labels, s * 16, Path.Combine(folder, string.Format("sheet_{0}.png", s)));
            Sheet(diffs, labels, s * 16, Path.Combine(folder, string.Format("diff_{0}.png", s)));
        }
        foreach (Bitmap b in thumbs) b.Dispose();
        foreach (Bitmap b in diffs) if (b != null) b.Dispose();

        StringBuilder text = new StringBuilder();
        r.Summary = string.Format(inv, "{0} frames ({1} render-only), {2:F2} ms a frame; shown time: {3} backwards, lag up to {4:F2} ms; {5} frozen, {6} jumps, {11} odd; stutter {7:P1} of the screen; flicker {9:P1} of the screen{10}; pacing spread {8:F1} ms",
            n, r.RenderOnly, r.MeanFrameMs, r.Backwards, r.MaxLagMs, r.Frozen, r.Jumps, haveBoth ? r.StutterArea : 0.0, r.PresentSpreadMs,
            r.FlickerArea, r.FlickerLimit > 2.0 ? " (frame types alternate: judged at 4 levels)" : "", r.Odd);
        text.AppendLine(r.Summary);
        text.AppendLine("frame,wallMs,dWallMs,shownMs,dShownMs,steps,alpha,renderOnly,change,changePerMs,presentGapMs,flags");
        for (int i = 0; i < n; i++)
            text.AppendLine(string.Format(inv, "{0},{1:F3},{2:F3},{3:F3},{4:F3},{5},{6:F4},{7},{8:F3},{9:F3},{10:F3},{11}", i, time[i], dWall[i], shown[i] - shown[0], dShown[i],
                tick[i], alpha[i], ro[i], mad[i], i > 0 && rate[i] >= 0 ? rate[i] : 0.0, present[i] - (shown[i] - shown[0]), i > 0 ? flag[i].Trim() : ""));
        File.WriteAllText(Path.Combine(folder, "analysis.txt"), text.ToString());
        return r;
    }
}
"@
}

[SartFrames]::Analyse((Resolve-Path $Folder).Path)
