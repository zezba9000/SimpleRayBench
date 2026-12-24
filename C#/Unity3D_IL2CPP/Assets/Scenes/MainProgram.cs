using SimpleRayBench;
using UnityEngine;
using UnityEngine.UI;

public class MainProgram : MonoBehaviour
{
	private RawMovie movie;
    private string log;

	private void OnEnable()
    {
        Application.logMessageReceived += HandleLog;
    }

    private void OnDisable()
    {
        Application.logMessageReceived -= HandleLog;
    }

	private void HandleLog(string logString, string stackTrace, LogType type)
    {
        log += logString + "\n";
    }

	private void OnGUI()
	{
		if (GUI.Button(new Rect(10, 10, 64, 32), "Run")) movie = Benchmark_Main.Run();
		if (GUI.Button(new Rect(10, 10 + 32 + 4, 64, 32), "Save")) Benchmark_Main.Save(movie);
        GUI.TextArea(new Rect(10, 10 + (32 + 4) * 2, 512, 512), log);
	}
}
